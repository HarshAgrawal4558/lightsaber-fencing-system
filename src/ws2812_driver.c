#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/CortexM.h"
#include "ws2812_driver.h"


// WS2812B driver for TM4C123 at 80 MHz
// Data output pin: PB5
// Color order: GRB
// Note: WS2812B timing is strict, so interrupts are disabled while transmitting.

#define WS2812_PORTB_MASK 0x20      // PB5
#define WS2812_PIN        (*((volatile uint32_t *)0x400053FC))

// --------------------
// Public API prototypes
// --------------------
void WS2812_Init(void);
void WS2812_SendBit(uint8_t bit);
void WS2812_SendByte(uint8_t byte);
void WS2812_SendColor(uint8_t red, uint8_t green, uint8_t blue);
void WS2812_Show(void);
void WS2812_SetAll(uint8_t red, uint8_t green, uint8_t blue, uint16_t count);

// --------------------
// Private helper
// --------------------
static void WS2812_DelayCycles(uint32_t cycles){
  while(cycles--){
    __asm(" NOP");
  }
}

// --------------------
// Initialize PB5 as digital output
// --------------------
void WS2812_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x02;          // enable clock for Port B
  while((SYSCTL_PRGPIO_R & 0x02) == 0){}

  GPIO_PORTB_AMSEL_R &= ~WS2812_PORTB_MASK;
  GPIO_PORTB_PCTL_R  &= ~0x00F00000;
  GPIO_PORTB_AFSEL_R &= ~WS2812_PORTB_MASK;
  GPIO_PORTB_DIR_R   |= WS2812_PORTB_MASK;
  GPIO_PORTB_DEN_R   |= WS2812_PORTB_MASK;

  WS2812_PIN = 0x00;
}

// --------------------
// Send one WS2812 bit
// Assumes 80 MHz system clock
// --------------------
void WS2812_SendBit(uint8_t bit){
  if(bit){
    // logic 1: high longer, low shorter
    WS2812_PIN = WS2812_PORTB_MASK;
    WS2812_DelayCycles(60);   // about 0.75 us
    WS2812_PIN = 0x00;
    WS2812_DelayCycles(28);   // about 0.35 us
  } else {
    // logic 0: high shorter, low longer
    WS2812_PIN = WS2812_PORTB_MASK;
    WS2812_DelayCycles(28);   // about 0.35 us
    WS2812_PIN = 0x00;
    WS2812_DelayCycles(60);   // about 0.75 us
  }
}

// --------------------
// Send one byte MSB first
// --------------------
void WS2812_SendByte(uint8_t byte){
  int i;
  for(i = 7; i >= 0; i--){
    WS2812_SendBit((byte >> i) & 0x01);
  }
}

// --------------------
// Send one LED color in GRB order
// --------------------
void WS2812_SendColor(uint8_t red, uint8_t green, uint8_t blue){
  WS2812_SendByte(green);
  WS2812_SendByte(red);
  WS2812_SendByte(blue);
}

// --------------------
// Latch / reset signal
// Keep line low for >50 us
// --------------------
void WS2812_Show(void){
  WS2812_PIN = 0x00;
  WS2812_DelayCycles(5000);
}

// --------------------
// Send the same color to count LEDs in a strip
// --------------------
void WS2812_SetAll(uint8_t red, uint8_t green, uint8_t blue, uint16_t count){
  uint16_t i;
  DisableInterrupts();
  for(i = 0; i < count; i++){
    WS2812_SendColor(red, green, blue);
  }
  EnableInterrupts();
  WS2812_Show();
}

/*
Example usage:

#include "../inc/Clock.h"
#include "ws2812_driver.c"

void DelayMs(uint32_t n){
  uint32_t volatile time;
  while(n){
    time = 72724*2/91;
    while(time){
      time--;
    }
    n--;
  }
}

int main(void){
  Clock_InitFastest();
  WS2812_Init();

  while(1){
    WS2812_SetAll(255,0,0,8);   // red on 8 LEDs
    DelayMs(500);
    WS2812_SetAll(0,255,0,8);   // green
    DelayMs(500);
    WS2812_SetAll(0,0,255,8);   // blue
    DelayMs(500);
  }
}
*/
