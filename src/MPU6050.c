#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/I2C0.h"
#include "MPU6050.h"

#define I2C_MCS_ACK    0x00000008
#define I2C_MCS_STOP   0x00000004
#define I2C_MCS_START  0x00000002
#define I2C_MCS_RUN    0x00000001
#define I2C_MCS_BUSY   0x00000001

// --------------------
// Low-level read helpers
// --------------------
// These are added because your provided I2C file supports generic
// send/receive operations, but not "register read with repeated start"
// for register-based devices like the MPU-6050.

static uint8_t MPU6050_ReadRegister(uint8_t reg){
  // Step 1: write register address
  while(I2C0_MCS_R & I2C_MCS_BUSY){}
  I2C0_MSA_R = (MPU6050_ADDR << 1) & 0xFE;   // write mode
  I2C0_MDR_R = reg;
  I2C0_MCS_R = I2C_MCS_START | I2C_MCS_RUN;
  while(I2C0_MCS_R & I2C_MCS_BUSY){}

  // Step 2: repeated start + read one byte
  I2C0_MSA_R = (MPU6050_ADDR << 1) | 0x01;   // read mode
  I2C0_MCS_R = I2C_MCS_START | I2C_MCS_STOP | I2C_MCS_RUN;
  while(I2C0_MCS_R & I2C_MCS_BUSY){}

  return (uint8_t)(I2C0_MDR_R & 0xFF);
}

static void MPU6050_ReadRegisterBurst(uint8_t reg, uint8_t *buf, uint8_t count){
  uint8_t i;

  if(count == 0) return;

  // Step 1: write starting register address
  while(I2C0_MCS_R & I2C_MCS_BUSY){}
  I2C0_MSA_R = (MPU6050_ADDR << 1) & 0xFE;   // write mode
  I2C0_MDR_R = reg;
  I2C0_MCS_R = I2C_MCS_START | I2C_MCS_RUN;
  while(I2C0_MCS_R & I2C_MCS_BUSY){}

  // Step 2: repeated start and read burst
  I2C0_MSA_R = (MPU6050_ADDR << 1) | 0x01;   // read mode

  if(count == 1){
    I2C0_MCS_R = I2C_MCS_START | I2C_MCS_STOP | I2C_MCS_RUN;
    while(I2C0_MCS_R & I2C_MCS_BUSY){}
    buf[0] = (uint8_t)(I2C0_MDR_R & 0xFF);
    return;
  }

  // first byte
  I2C0_MCS_R = I2C_MCS_START | I2C_MCS_ACK | I2C_MCS_RUN;
  while(I2C0_MCS_R & I2C_MCS_BUSY){}
  buf[0] = (uint8_t)(I2C0_MDR_R & 0xFF);

  // middle bytes
  for(i = 1; i < count - 1; i++){
    I2C0_MCS_R = I2C_MCS_ACK | I2C_MCS_RUN;
    while(I2C0_MCS_R & I2C_MCS_BUSY){}
    buf[i] = (uint8_t)(I2C0_MDR_R & 0xFF);
  }

  // last byte
  I2C0_MCS_R = I2C_MCS_STOP | I2C_MCS_RUN;
  while(I2C0_MCS_R & I2C_MCS_BUSY){}
  buf[count - 1] = (uint8_t)(I2C0_MDR_R & 0xFF);
}

// --------------------
// Public driver API
// --------------------

void MPU6050_WriteByte(uint8_t reg, uint8_t data){
  I2C_Send2(MPU6050_ADDR, reg, data);
}

uint8_t MPU6050_ReadByte(uint8_t reg){
  return MPU6050_ReadRegister(reg);
}

void MPU6050_ReadBytes(uint8_t reg, uint8_t *data, uint8_t count){
  MPU6050_ReadRegisterBurst(reg, data, count);
}

uint8_t MPU6050_WhoAmI(void){
  return MPU6050_ReadByte(MPU6050_REG_WHO_AM_I);
}

void MPU6050_Init(void){
  // Wake up MPU-6050
  MPU6050_WriteByte(MPU6050_REG_PWR_MGMT_1, 0x00);

  // Sample rate divider
  MPU6050_WriteByte(MPU6050_REG_SMPLRT_DIV, 0x07);

  // DLPF config
  MPU6050_WriteByte(MPU6050_REG_CONFIG, 0x00);

  // Gyro full scale = +/-250 deg/s
  MPU6050_WriteByte(MPU6050_REG_GYRO_CONFIG, 0x00);

  // Accel full scale = +/-2g
  MPU6050_WriteByte(MPU6050_REG_ACCEL_CONFIG, 0x00);
}

void MPU6050_ReadRaw(MPU6050_Data_t *data){
  uint8_t raw[14];

  MPU6050_ReadBytes(MPU6050_REG_ACCEL_XOUT_H, raw, 14);

  data->accelX = (int16_t)((raw[0] << 8) | raw[1]);
  data->accelY = (int16_t)((raw[2] << 8) | raw[3]);
  data->accelZ = (int16_t)((raw[4] << 8) | raw[5]);

  data->temp   = (int16_t)((raw[6] << 8) | raw[7]);

  data->gyroX  = (int16_t)((raw[8] << 8) | raw[9]);
  data->gyroY  = (int16_t)((raw[10] << 8) | raw[11]);
  data->gyroZ  = (int16_t)((raw[12] << 8) | raw[13]);
}

float MPU6050_AccelX_G(MPU6050_Data_t *data){
  return ((float)data->accelX) / 16384.0f;
}

float MPU6050_AccelY_G(MPU6050_Data_t *data){
  return ((float)data->accelY) / 16384.0f;
}

float MPU6050_AccelZ_G(MPU6050_Data_t *data){
  return ((float)data->accelZ) / 16384.0f;
}

float MPU6050_GyroX_DPS(MPU6050_Data_t *data){
  return ((float)data->gyroX) / 131.0f;
}

float MPU6050_GyroY_DPS(MPU6050_Data_t *data){
  return ((float)data->gyroY) / 131.0f;
}

float MPU6050_GyroZ_DPS(MPU6050_Data_t *data){
  return ((float)data->gyroZ) / 131.0f;
}

float MPU6050_TempC(MPU6050_Data_t *data){
  return ((float)data->temp) / 340.0f + 36.53f;
}
