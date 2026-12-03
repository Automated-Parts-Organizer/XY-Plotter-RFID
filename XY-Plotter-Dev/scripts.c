#include "scripts.h"

struct box
{
    int part_id;

};


bool sorting_algorithm(){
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
            }
        }
    }
    if(timeout <= 0){
        return false;
    }

    //get data of the object based off database

    //load cell things


    //move part movement section here

}

