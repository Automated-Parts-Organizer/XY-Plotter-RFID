#include "cybsp.h"
#include "xmc_spi.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>
#include "pinHeaders.h"

#define RC522_SPI CYBSP_DEBUG_UART_HW
#define RC522_SS  XMC_SPI_CH_SLAVE_SELECT_0

#define RC522_VERSION_REG 0x37

#define SPI_RX_FLAGS ( \
    XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION | \
    XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION \
)

bool RC522_Transmit(uint8_t tx, uint8_t* rx);
bool RC522_Read(uint8_t reg, uint8_t *value);
bool RC522_Write(uint8_t reg, uint8_t value);
void RC522_reset(void);
void RC522_AntennaInit(void);
void RC522_Configure(void);
bool RC522_CalculateCRC(uint8_t *data, uint8_t length, uint8_t result[2]);
void RC522_FullConfig();    //just run this before the loop
