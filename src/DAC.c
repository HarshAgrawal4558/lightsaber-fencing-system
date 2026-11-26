/**
 * @file DAC.c
 * @author your name (you@domain.com)
 * @brief Low level driver for the DAC. Documentation comments are specifically
 *        for the TLV5618 12-bit SPI DAC. Modify for your particular DAC.
 * @version 0.3.0
 * @date 2023-02-14
 *
 * @copyright Copyright (c) 2023
 * @note Reference datasheet:
 *      https://www.ti.com/lit/ds/symlink/tlv5618a.pdf?ts=1676400608127&ref_url=https%253A%252F%252Fwww.google.com%252F
 */

#include "DAC.h"
#include "../inc/tm4c123gh6pm.h"

// int dac_init() {
//     /**
//      * Unified_Port_Init in Lab5.c calls Port_D_Init, which initializes the Port
//      * D GPIOs for the appropriate alternate functionality (SSI).
//      *
//      * According to Table 15-1. SSI Signals in the datasheet, this corresponds
//      * to SSI1. The corresponding Valvanoware register defines are at L302 and
//      * L2670 in inc/tm4c123gh6pm.h. Use this in combination with the datasheet
//      * or any existing code to write your driver! An example of how to
//      * initialize SSI is found in L741 in inc/ST7735.c.
//      */
//     return 1; // UNIMPLEMENTED
// }

#include "DAC.h"
#include "../inc/tm4c123gh6pm.h"

void dac_init(void){

    // Enable SSI1 and Port D
    SYSCTL_RCGCSSI_R |= 0x02;   // SSI1
    SYSCTL_RCGCGPIO_R |= 0x08;  // Port D
    while((SYSCTL_PRGPIO_R & 0x08) == 0){};

    // UNLOCK PORT D
    GPIO_PORTD_LOCK_R = 0x4C4F434B;
    GPIO_PORTD_CR_R |= 0x0B;  // PD0, PD1, PD3

    // Disable analog
    GPIO_PORTD_AMSEL_R &= ~0x0B;

    // Alternate function
    GPIO_PORTD_AFSEL_R |= 0x0B;

    // PCTL for SSI1
    GPIO_PORTD_PCTL_R =
      (GPIO_PORTD_PCTL_R & 0xFFFF0F00)
      | 0x00002022;

    GPIO_PORTD_DEN_R |= 0x0B;

    // Disable SSI1
    SSI1_CR1_R = 0;

    // System clock
    SSI1_CC_R = 0;

    // Prescaler
    SSI1_CPSR_R = 2;

    // 16-bit, CPHA=1
    SSI1_CR0_R = 0x000F | (1<<6);

    // Enable SSI1
    SSI1_CR1_R |= 0x02;
}

void dac_output(uint16_t data){

    data &= 0x0FFF;
    uint16_t command = data; 

    while((SSI1_SR_R & 0x02) == 0){}
    SSI1_DR_R = command;

    while((SSI1_SR_R & 0x10) != 0){}
}
// int dac_output(uint16_t data) {
//     // An example of how to send data via SSI is found in L534 of inc/ST7735.c.
//     // Remember that 4 out of the 16 bits is for DAC operation. The last 12 bits
//     // are for data. Read the datasheet! 
//     return 1; // UNIMPLEMENTED
// }
