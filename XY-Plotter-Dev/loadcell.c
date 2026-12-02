#include "loadcell.h"

// Haven't tested for this because we don't currently have bridge ADC

static int32_t zero_offset = 0;
static float counts_per_gram = 0.0f;


void pulse(uint8_t x){  //pulses x amount of times
    for(int i = 0; i < x; ++i){
        XMC_GPIO_SetOutputHigh(SCK_PORT, SCK_PIN);
        XMC_DelayUs(1);
        XMC_GPIO_SetOutputLow(SCK_PORT, SCK_PIN);
        XMC_DelayUs(1);
    }
}

bool HX711_Read(int32_t *result){
    if (result == NULL)
        return false;

    // Keep the clock LOW while waiting.
    XMC_GPIO_SetOutputLow(SCK_PORT, SCK_PIN);

    // Wait up to 500 ms for DOUT to go LOW.
    bool ready = false;

    for (uint32_t t = 0; t < 500; ++t){
        if (XMC_GPIO_GetInput(DATA_PORT, DATA_PIN) == 0) {
            ready = true;
            break;
        }

        XMC_Delay(1);
    }

    if (!ready)
        return false;
    uint32_t data = 0;

    //reading in the data 24 times
    for(int i = 0; i < 24; ++i){
        XMC_GPIO_SetOutputHigh(SCK_PORT, SCK_PIN);
        XMC_DelayUs(1);
        data <<= 1;

        if(XMC_GPIO_GetInput(DATA_PORT, DATA_PIN)){
            data |= 1;
        }

        XMC_GPIO_SetOutputLow(SCK_PORT, SCK_PIN);
        XMC_DelayUs(1);
    }

    pulse(1); //setting gain to 128

    if(data & 0x800000U){
        *result = (int32_t)((int64_t)data - 0x1000000);
    }   else {
        *result = (int32_t) data;
    }

    return true;
}

bool tare(uint8_t samples)
{
    if (samples == 0)
        return false;

    int64_t total = 0;
    int32_t raw;

    for (uint8_t i = 0; i < samples; i++)
    {
        if (!HX711_Read(&raw))
            return false;

        total += raw;
    }

    zero_offset = (int32_t)(total / samples);

    return true;
}

int32_t getTaredRaw(int32_t data)
{
    return data - zero_offset;
}

int getUnits(int32_t data, int32_t countsPerUnit){
    return ((data < 0) == (countsPerUnit < 0)) ? ((data + countsPerUnit/2)/countsPerUnit) : ((data - countsPerUnit/2)/countsPerUnit);
}

// Call with a known calibration weight
// already resting on the load cell.
bool calibrate(float knownGrams)
{
    if (knownGrams <= 0.0f)
        return false;

    int32_t raw;

    if (!HX711_Read(&raw))
        return false;

    counts_per_gram =((float)raw - (float)zero_offset) /knownGrams;

    return counts_per_gram != 0.0f;
}

int32_t convertToGrams(int32_t data)
{
    if (counts_per_gram == 0.0f)
        return 0; // Not calibrated

    float grams =
        ((float)data - (float)zero_offset) /
        counts_per_gram;

    // Round to nearest whole gram.
    return (int)(grams + (grams >= 0 ? 0.5f : -0.5f));
}