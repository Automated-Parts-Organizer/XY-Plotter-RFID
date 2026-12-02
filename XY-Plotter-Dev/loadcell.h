#include "cybsp.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>
#include "pinHeaders.h"

void pulse(uint8_t x);
bool HX711_Read(int32_t *result);
bool tare(uint8_t samples);
bool calibrate(float known_grams);
int32_t convertToGrams(int32_t data);
int32_t getTaredRaw(int32_t data);
int getUnits(int32_t data, int32_t countsPerUnit);