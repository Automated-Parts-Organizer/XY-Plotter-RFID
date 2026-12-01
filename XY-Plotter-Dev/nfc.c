#include "nfc.h"

bool NFC_Comm(const uint8_t *tx, uint8_t tx_len, uint8_t tx_bits, uint8_t *rx, uint8_t *rx_len, uint8_t *rx_bits) {
    if (!tx || !rx || !rx_len || !rx_bits || tx_len == 0 || tx_len > 64 || tx_bits > 7) return false;

    // Stop previous operation, clear IRQ and FIFO.
    if (!RC522_Write(REG_COMMAND, 0x00) || !RC522_Write(REG_COMIRQ, 0x7F) || !RC522_Write(REG_FIFO_LEVEL, 0x80)) return false;

    // Load outgoing data into the FIFO.
    for (uint8_t i = 0; i < tx_len; i++) {
        if (!RC522_Write(REG_FIFO_DATA, tx[i])) return false;
    }

    // Transmit the data to the tag.
    if (!RC522_Write(REG_BIT_FRAMING, tx_bits) || !RC522_Write(REG_COMMAND, 0x0C) || !RC522_Write(REG_BIT_FRAMING, 0x80 | tx_bits)) return false;

    bool received = false;

    // Poll until a reply or timeout.
    for(int i = 0; i < 500; ++i) {
        uint8_t irq;

        if (!RC522_Read(REG_COMIRQ, &irq)) break;

        if (irq & 0x20) { // RxIRq
            received = true;
            break;
        }

        if (irq & 0x01) // TimerIRq
            break;
    }

    // Clear StartSend.
    if (!RC522_Write(REG_BIT_FRAMING, tx_bits)) return false;

    if (!received) return false;

    uint8_t error;
    if (!RC522_Read(REG_ERROR, &error)) return false;

    if (error & 0x1B) return false;

    uint8_t count;
    if (!RC522_Read(REG_FIFO_LEVEL, &count)) return false;

    if (count == 0 || count > *rx_len) return false;

    uint8_t control;
    if (!RC522_Read(REG_CONTROL, &control)) return false;

    *rx_len = count;
    *rx_bits = control & 0x07;

    for (uint8_t i = 0; i < count; i++) {
        if (!RC522_Read(REG_FIFO_DATA, &rx[i])) return false;
    }
    return true;
}

bool RC522_SelectNTAG(uint8_t uid[7])
{
    // Detect card.
    uint8_t request = 0x26;
    uint8_t atqa[2];
    uint8_t len = 2, bits = 0;

    if (!NFC_Comm(&request, 1, 7,
                  atqa, &len, &bits) ||
        len != 2 || bits != 0)
        return false;

    // NTAG21x uses two UID cascade levels.
    const uint8_t cascade[2] = {0x93, 0x95};

    for (uint8_t level = 0; level < 2; level++)
    {
        uint8_t anticoll[2] = {cascade[level], 0x20};
        uint8_t part[5];
        len = sizeof(part);
        bits = 0;

        if (!NFC_Comm(anticoll, 2, 0,
                      part, &len, &bits) ||
            len != 5 || bits != 0)
            return false;

        // Check BCC.
        if ((part[0] ^ part[1] ^ part[2] ^
             part[3]) != part[4])
            return false;

        // SELECT command.
        uint8_t select[9] = {
            cascade[level], 0x70,
            0, 0, 0, 0, 0, 0, 0
        };

        memcpy(&select[2], part, 5);

        if (!RC522_CalculateCRC(select, 7, &select[7]))
            return false;

        uint8_t sak[3];
        len = sizeof(sak);
        bits = 0;

        if (!NFC_Comm(select, 9, 0,
                      sak, &len, &bits) ||
            len != 3 || bits != 0)
            return false;

        uint8_t crc[2];

        if (!RC522_CalculateCRC(sak, 1, crc) ||
            sak[1] != crc[0] ||
            sak[2] != crc[1])
            return false;

        if (level == 0)
        {
            if (part[0] != 0x88 ||
                !(sak[0] & 0x04))
                return false;

            memcpy(uid, &part[1], 3);
        }
        else
        {
            if (sak[0] != 0x00 || part[0] == 0x88)
                return false;

            memcpy(&uid[3], part, 4);
        }
    }

    return true;
}


bool GetNTAGVersion(uint8_t *storage_size)
{
    uint8_t command[3] = {0x60, 0, 0};

    if (!RC522_CalculateCRC(command, 1, &command[1]))
        return false;

    uint8_t response[10];
    uint8_t len = sizeof(response);
    uint8_t bits = 0;

    if (!NFC_Comm(command, 3, 0,response, &len, &bits) ||len != 10 || bits != 0)return false;

    uint8_t crc[2];

    if (!RC522_CalculateCRC(response, 8, crc))return false;

    if (crc[0] != response[8] ||crc[1] != response[9])return false;

    if (response[1] != 0x04 ||response[2] != 0x04 ||response[7] != 0x03)return false;

    uint8_t size = response[6];

    if (size != 0x0F && // NTAG213
        size != 0x11 && // NTAG215
        size != 0x13)   // NTAG216
        return false;

    *storage_size = size;
    return true;
}



bool ReadTagData(uint8_t page, uint8_t data[16])
{
    // Common user-memory range of NTAG213/215/216.
    // Four pages must fit within pages 4-39.
    if (page < 4 || page > 36)
        return false;

    uint8_t command[4] = {0x30, page, 0, 0};

    if (!RC522_CalculateCRC(command, 2, &command[2]))
        return false;

    uint8_t response[18];
    uint8_t len = sizeof(response);
    uint8_t bits = 0;

    if (!NFC_Comm(command, 4, 0,
                  response, &len, &bits))
        return false;

    if (len != 18 || bits != 0)
        return false;

    // Verify CRC on received data.
    uint8_t crc[2];

    if (!RC522_CalculateCRC(response, 16, crc))
        return false;

    if (crc[0] != response[16] ||
        crc[1] != response[17])
        return false;

    memcpy(data, response, 16);
    return true;
}


bool WriteTagData(uint8_t page, const uint8_t data[4])
{
    // Avoid manufacturer and configuration pages.
    if (page < 4 || page > 39)
        return false;

    uint8_t command[8] = {
        0xA2,
        page,
        data[0], data[1], data[2], data[3],
        0, 0
    };

    // Append hardware-calculated CRC.
    if (!RC522_CalculateCRC(command, 6, &command[6]))
        return false;

    uint8_t response[2];
    uint8_t len = sizeof(response);
    uint8_t bits = 0;

    if (!NFC_Comm(command, 8, 0,
                  response, &len, &bits))
        return false;

    // NTAG ACK is four bits containing 0xA.
    return len == 1 &&
           bits == 4 &&
           (response[0] & 0x0F) == 0x0A;
}

void RC522_HaltA(void)
{
    uint8_t cmd[4] = {0x50, 0x00, 0, 0};

    if (!RC522_CalculateCRC(cmd, 2, &cmd[2]))
        return;

    uint8_t response[3];
    uint8_t len = sizeof(response);
    uint8_t bits = 0;

    // A successful HALT normally receives no reply.
    (void)NFC_Comm(cmd, 4, 0,
                   response, &len, &bits);
}


static bool tag_selected = false;

bool RC522_IsTagPresent(void)
{
    uint8_t uid[7];

    // Detect tag and run anticollision/selection.
    tag_selected = RC522_SelectNTAG(uid);

    return tag_selected;
}


bool RC522_WriteTag(uint8_t page, const uint8_t data[4])
{
    if (!tag_selected)
        return false;

    bool success = false;

    if (data != NULL && page >= 4 && page <= 36)
    {
        uint8_t model;

        if (GetNTAGVersion(&model) &&
            WriteTagData(page, data))
        {
            uint8_t readback[16];

            if (ReadTagData(page, readback))
            {
                success =
                    memcmp(data, readback, 4) == 0;
            }
        }
    }

    RC522_HaltA();
    tag_selected = false;

    return success;
}

bool RC522_ReadTag(uint8_t page, uint8_t data[16])
{
    if (!tag_selected || !data)
        return false;

    bool success = false;
    uint8_t model;

    if (GetNTAGVersion(&model))
    {
        success = ReadTagData(page, data);
    }

    RC522_HaltA();
    tag_selected = false;

    return success;
}
