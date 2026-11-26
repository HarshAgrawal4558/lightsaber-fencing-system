#include <stdint.h>
#include <stdbool.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/UART5.h"

// ------------------------------------------------------------
// ESP UART driver for TM4C123
// Based on the user's Lab4E_Main test code
// UART5 on PE4/PE5 at 9600 baud
// ------------------------------------------------------------

static char esp_tx_buf[64];
static char esp_rx_buf[128];
static uint32_t esp_rx_pos = 0;

static void SendDec(uint32_t val)
{
    char buf[12];
    uint8_t i = 0;
    if (val == 0) { UART5_OutChar('0'); return; }
    while (val > 0) { buf[i++] = '0' + (val % 10); val /= 10; }
    while (i > 0)   { UART5_OutChar(buf[--i]); }
}

// --------------------
// Optional onboard LED heartbeat on Port F
// --------------------
void ESP_LED_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x20;
  while((SYSCTL_PRGPIO_R & 0x20) == 0){}
  GPIO_PORTF_DIR_R |= 0x0E;
  GPIO_PORTF_DEN_R |= 0x0E;
}

void ESP_LED_ToggleRed(void){
  GPIO_PORTF_DATA_R ^= 0x02;
}

// --------------------
// Initialize ESP UART link
// --------------------
void ESP_Init(void){
  UART5_Init();
}

// --------------------
// Send raw string to ESP
// --------------------
void ESP_SendString(char *pt){
  UART5_OutString(pt);
}

// --------------------
// Send one character to ESP
// --------------------
void ESP_SendChar(char data){
  UART5_OutChar(data);
}

// --------------------
// Read one character from ESP
// Blocking
// --------------------
char ESP_ReadChar(void){
  return UART5_InChar();
}

// --------------------
// Read a line from ESP until '\n'
// Buffer is null terminated
// --------------------
void ESP_ReadLine(char *buf, uint32_t max){
  char c;
  uint32_t i = 0;

  if(max == 0) return;

  while(i < (max - 1)){
    c = UART5_InChar();
    if(c == '\r'){
      continue;
    }
    if(c == '\n'){
      break;
    }
    buf[i++] = c;
  }
  buf[i] = '\0';
}

// --------------------
// Format and send A/B/C style data packet
// Format: A=<val>,B=<val>,C=<val>\n
// --------------------
void ESP_SendABC(int16_t sensor_a, int16_t sensor_b, int16_t sensor_c){
  int idx = 0;

  // A=
  esp_tx_buf[idx++] = 'A';
  esp_tx_buf[idx++] = '=';
  if(sensor_a < 0){
    esp_tx_buf[idx++] = '-';
    sensor_a = -sensor_a;
  }
  if(sensor_a >= 100) esp_tx_buf[idx++] = '0' + (sensor_a / 100);
  if(sensor_a >= 10)  esp_tx_buf[idx++] = '0' + ((sensor_a / 10) % 10);
  esp_tx_buf[idx++] = '0' + (sensor_a % 10);
  esp_tx_buf[idx++] = ',';

  // B=
  esp_tx_buf[idx++] = 'B';
  esp_tx_buf[idx++] = '=';
  if(sensor_b < 0){
    esp_tx_buf[idx++] = '-';
    sensor_b = -sensor_b;
  }
  if(sensor_b >= 100) esp_tx_buf[idx++] = '0' + (sensor_b / 100);
  if(sensor_b >= 10)  esp_tx_buf[idx++] = '0' + ((sensor_b / 10) % 10);
  esp_tx_buf[idx++] = '0' + (sensor_b % 10);
  esp_tx_buf[idx++] = ',';

  // C=
  esp_tx_buf[idx++] = 'C';
  esp_tx_buf[idx++] = '=';
  if(sensor_c < 0){
    esp_tx_buf[idx++] = '-';
    sensor_c = -sensor_c;
  }
  if(sensor_c >= 1000) esp_tx_buf[idx++] = '0' + (sensor_c / 1000);
  if(sensor_c >= 100)  esp_tx_buf[idx++] = '0' + ((sensor_c / 100) % 10);
  if(sensor_c >= 10)   esp_tx_buf[idx++] = '0' + ((sensor_c / 10) % 10);
  esp_tx_buf[idx++] = '0' + (sensor_c % 10);

  esp_tx_buf[idx++] = '\n';
  esp_tx_buf[idx] = '\0';

  UART5_OutString(esp_tx_buf);
}

// --------------------
// Optional receive buffer helpers
// --------------------
void ESP_ClearRxBuffer(void){
  uint32_t i;
  for(i = 0; i < sizeof(esp_rx_buf); i++){
    esp_rx_buf[i] = 0;
  }
  esp_rx_pos = 0;
}

char* ESP_GetRxBuffer(void){
  return esp_rx_buf;
}

uint32_t ESP_GetRxPos(void){
  return esp_rx_pos;
}

void ESP32_SendData(uint16_t lref, uint16_t rref,
                    uint16_t lsig, uint16_t rsig,
                    uint32_t lhit, uint32_t rhit)
{
    UART5_OutString("LREF="); SendDec(lref);
    UART5_OutString(",RREF="); SendDec(rref);
    UART5_OutString(",LSIG="); SendDec(lsig);
    UART5_OutString(",RSIG="); SendDec(rsig);
    UART5_OutString(",LHIT="); SendDec(lhit);
    UART5_OutString(",RHIT="); SendDec(rhit);
    UART5_OutChar('\n');
}

