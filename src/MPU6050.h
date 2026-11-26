#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdint.h>

#define MPU6050_ADDR              0x68

#define MPU6050_REG_SMPLRT_DIV    0x19
#define MPU6050_REG_CONFIG        0x1A
#define MPU6050_REG_GYRO_CONFIG   0x1B
#define MPU6050_REG_ACCEL_CONFIG  0x1C
#define MPU6050_REG_ACCEL_XOUT_H  0x3B
#define MPU6050_REG_PWR_MGMT_1    0x6B
#define MPU6050_REG_WHO_AM_I      0x75

typedef struct{
  int16_t accelX;
  int16_t accelY;
  int16_t accelZ;
  int16_t temp;
  int16_t gyroX;
  int16_t gyroY;
  int16_t gyroZ;
} MPU6050_Data_t;

void MPU6050_Init(void);
uint8_t MPU6050_WhoAmI(void);
void MPU6050_WriteByte(uint8_t reg, uint8_t data);
uint8_t MPU6050_ReadByte(uint8_t reg);
void MPU6050_ReadBytes(uint8_t reg, uint8_t *data, uint8_t count);
void MPU6050_ReadRaw(MPU6050_Data_t *data);

float MPU6050_AccelX_G(MPU6050_Data_t *data);
float MPU6050_AccelY_G(MPU6050_Data_t *data);
float MPU6050_AccelZ_G(MPU6050_Data_t *data);

float MPU6050_GyroX_DPS(MPU6050_Data_t *data);
float MPU6050_GyroY_DPS(MPU6050_Data_t *data);
float MPU6050_GyroZ_DPS(MPU6050_Data_t *data);

float MPU6050_TempC(MPU6050_Data_t *data);

#endif
