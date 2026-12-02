#include "rfid.h"

//transfer a single byte
bool RC522_Transmit(uint8_t tx, uint8_t* rx)
{
    uint32_t timeout = 1000000U;

    XMC_SPI_CH_ClearStatusFlag(RC522_SPI, SPI_RX_FLAGS);

    XMC_SPI_CH_Transmit(RC522_SPI, tx, XMC_SPI_CH_MODE_STANDARD);

    while (!(XMC_SPI_CH_GetStatusFlag(RC522_SPI)& SPI_RX_FLAGS))
    {
        if(--timeout == 0U){
            return false;
        }
    }

    *rx = (uint8_t)XMC_SPI_CH_GetReceivedData(RC522_SPI);

    XMC_SPI_CH_ClearStatusFlag(RC522_SPI, SPI_RX_FLAGS);
    return true;
}


//read a register from the RFID reader
bool RC522_Read(uint8_t reg, uint8_t *value)
{
    uint8_t temp;

    XMC_GPIO_SetOutputLow(RC522_SS);

    bool success = RC522_Transmit(
        ((reg << 1) & 0x7E) | 0x80,
        &temp
    );

    if (success)
        success = RC522_Transmit(0x00, value);

    XMC_GPIO_SetOutputHigh(RC522_SS);

    return success;
}

//write to a register in the RFID reader
bool RC522_Write(uint8_t reg, uint8_t value)
{
    uint8_t temp;

    XMC_GPIO_SetOutputLow(RC522_SS);

    bool success = RC522_Transmit(
        (reg << 1) & 0x7E,
        &temp
    );

    if (success)
        success = RC522_Transmit(value, &temp);

    XMC_GPIO_SetOutputHigh(RC522_SS);

    return success;
}

void RC522_reset(void)
{
    XMC_GPIO_SetOutputLow(RC522_RST);
    XMC_DelayUs(10);
    XMC_GPIO_SetOutputHigh(RC522_RST);
    XMC_Delay(50);
}


void RC522_AntennaInit(void)
{
    uint8_t value = 0;
    if (RC522_Read(0x14, &value))
    {
        RC522_Write(0x14, value | 0x03);
    }
}

void RC522_Configure(void)
{
    // Soft reset
    RC522_Write(0x01, 0x0F);
    XMC_Delay(50);

    // Timer configuration
    RC522_Write(0x2A, 0x80);
    RC522_Write(0x2B, 0xA9);
    RC522_Write(0x2C, 0x03);
    RC522_Write(0x2D, 0xE8);

    // RF settings
    RC522_Write(0x15, 0x40);
    RC522_Write(0x11, 0x3D);

    RC522_AntennaInit();
}

bool RC522_CalculateCRC(uint8_t *data, uint8_t length, uint8_t result[2])
{
    // Stop current command
    if (!RC522_Write(0x01, 0x00)) return false;

    // Clear CRC completion interrupt
    if (!RC522_Write(0x05, 0x04)) return false;

    // Flush FIFO
    if (!RC522_Write(0x0A, 0x80)) return false;

    // Load data into FIFO
    for (uint8_t i = 0; i < length; i++)
    {
        if (!RC522_Write(0x09, data[i]))
            return false;
    }

    // Start hardware CRC calculation
    if (!RC522_Write(0x01, 0x03)) return false;

    // Wait for CRC calculation to finish
    uint8_t irq = 0;
    uint32_t timeout = 10000;

    do {
        if (!RC522_Read(0x05, &irq)) return false;
        if (irq & 0x04) break;
    } while (--timeout);

    if (!(irq & 0x04)) return false;

    // Retrieve CRC result
    if (!RC522_Read(0x22, &result[0])) return false;
    if (!RC522_Read(0x21, &result[1])) return false;

    return true;
}


bool RC522_FullConfig()
{
    // cybsp_init() must already have initialized SPI2_CH0.
    XMC_GPIO_SetHardwareControl(
        RC522_SS,
        XMC_GPIO_HWCTRL_DISABLED
    );

    XMC_GPIO_SetMode(
        RC522_SS,
        XMC_GPIO_MODE_OUTPUT_PUSH_PULL
    );

    XMC_GPIO_SetOutputHigh(RC522_SS);

    RC522_reset();

    // Verify SPI communication before configuring RF.
    uint8_t version = 0;

    if (!RC522_Read(RC522_VERSION_REG, &version))
        return false;

    if (version == 0x00 || version == 0xFF)
        return false;

    RC522_Configure();
    return true;
}
