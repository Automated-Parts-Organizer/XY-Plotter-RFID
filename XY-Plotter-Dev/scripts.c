#include "scripts.h"
#include "loadcell.h"

struct box
{
    int part_id;

};


bool sorting_algorithm()
{
    return false;
}

bool fetch_box(int part_number)
{
    return false;
}

bool return_box()
{
    int timeout = 500;
    uint8_t part_id = -1;
    while(timeout > 0){
        
        --timeout;
        uint8_t data[16] = {0};
        if (RC522_IsTagPresent())
        {
            if (RC522_ReadTag(4, data))
            {
                part_id = data[0];
                break;
            }
        }
    }
    if(timeout <= 0){
        return false;
    }

    //get data of the object based off database

    //load cell things
    pulse(25);  //making sure that the load cell is in the correct settings
    int32_t raw_adc_value = 0;
    int tempWeight = 0;
    int units = -1;
    timeout = 100;
    while(timeout > 0){
        --timeout;
            if(HX711_Read(&raw_adc_value)){
            int32_t val = getTaredRaw(raw_adc_value);
            units = getUnits(val, tempWeight);
        }
    }
    if(timeout <= 0){
        return false;
    }

    // send data over uart

    //move part movement section here

}

