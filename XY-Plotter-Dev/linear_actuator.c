#include "linear_actuator.h"
#include "cybsp.h"

// Hook control functions
// Pin 0.3 - EN1
// Pin 0.4 - IN1
// Pin 0.6 - IN2

void move_hook_down(){
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 4);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 6);
    XMC_Delay(2000);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 4);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 6);
}

void move_hook_up(){
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 4);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 6);
    XMC_Delay(2000);
    XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT0, 3);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 4);
    XMC_GPIO_SetOutputLow(XMC_GPIO_PORT0, 6);
}
