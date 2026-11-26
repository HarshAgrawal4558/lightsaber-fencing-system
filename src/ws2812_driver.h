#ifndef WS2812_DRIVER_H
#define WS2812_DRIVER_H

#include <stdint.h>

// Initialize GPIO for WS2812 (PB5)
void WS2812_Init(void);

// Send one bit (internal use but exposed for flexibility)
void WS2812_SendBit(uint8_t bit);

// Send one byte MSB first
void WS2812_SendByte(uint8_t byte);

// Send one LED color (GRB order internally handled)
void WS2812_SendColor(uint8_t red, uint8_t green, uint8_t blue);

// Latch/reset signal (>50us low)
void WS2812_Show(void);

// Set entire strip to one color
void WS2812_SetAll(uint8_t red, uint8_t green, uint8_t blue, uint16_t count);

#endif
