#include "rfid.h"
#include "string.h"

#define REG_COMMAND     0x01
#define REG_COMIRQ      0x04
#define REG_ERROR       0x06
#define REG_FIFO_DATA   0x09
#define REG_FIFO_LEVEL  0x0A
#define REG_CONTROL     0x0C
#define REG_BIT_FRAMING 0x0D


bool NFC_Comm(const uint8_t *tx, uint8_t tx_len, uint8_t tx_bits, uint8_t *rx, uint8_t *rx_len, uint8_t *rx_bits);
bool RC522_SelectNTAG(uint8_t uid[7]);
bool GetNTAGVersion(uint8_t *storage_size);
bool ReadTagData(uint8_t page, uint8_t data[16]);
bool WriteTagData(uint8_t page, const uint8_t data[4]);
bool RC522_IsTagPresent(void);
bool RC522_WriteTag(uint8_t page, const uint8_t data[4]);
bool RC522_ReadTag(uint8_t page, uint8_t data[16]);

//Only functions that should be used is RC522_IsTagPresent, RC522_ReadTag, RC522_WriteTag
