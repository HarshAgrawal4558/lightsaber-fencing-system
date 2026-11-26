#ifndef ESP_UART_DRIVER_H
#define ESP_UART_DRIVER_H

#include <stdint.h>

// Initialize UART5 for ESP communication
void ESP_Init(void);

// --------------------
// Transmission functions
// --------------------

void ESP32_SendData(uint16_t lref, uint16_t rref,
                    uint16_t lsig, uint16_t rsig,
                    uint32_t lhit, uint32_t rhit);

// Send a null-terminated string
void ESP_SendString(char *pt);

// Send a single character
void ESP_SendChar(char data);

// Send formatted A/B/C sensor packet
// Format: A=<val>,B=<val>,C=<val>\n
void ESP_SendABC(int16_t sensor_a, int16_t sensor_b, int16_t sensor_c);

// --------------------
// Receive functions
// --------------------

// Blocking read of one character
char ESP_ReadChar(void);

// Read line until '\n'
void ESP_ReadLine(char *buf, uint32_t max);

// --------------------
// Optional LED helpers
// --------------------

void ESP_LED_Init(void);
void ESP_LED_ToggleRed(void);

// --------------------
// RX buffer helpers
// --------------------

void ESP_ClearRxBuffer(void);
char* ESP_GetRxBuffer(void);
uint32_t ESP_GetRxPos(void);

#endif
