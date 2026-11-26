// File **********Switch.c***********
// Spring 2025

// define your hardware interface



#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Switch.h"
#include "../inc/tm4c123gh6pm.h"

void Switch_Init(void){
    SYSCTL_RCGCGPIO_R |= 0x04;          // Enable Port C clock
    while((SYSCTL_PRGPIO_R & 0x04)==0);

    GPIO_PORTC_DIR_R &= ~0x50;         // PC4, PC6 input (0b01010000)
    GPIO_PORTC_DEN_R |= 0x50;          // digital enable

    // No internal pullups since you are using external pull-downs
}
uint32_t Switch_In(void){
    return GPIO_PORTC_DATA_R & 0x50;   // return only PC4 & PC6
} 
