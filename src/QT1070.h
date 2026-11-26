// File **********QT1070.h***********
// Driver for Atmel AT42QT1070 7-key capacitive touch sensor IC
// Interface: I2C0 (PB2=SCL, PB3=SDA), PB0=RESET, PB1=CHANGE
// Reference: Atmel AT42QT1070 Datasheet 9596C-AT42-05/2013
//
// Application: Fencing game hit detection
// KEY0 = Left abdomen electrode
// KEY1 = Right abdomen electrode

#ifndef QT1070_H
#define QT1070_H

#include <stdint.h>

// ---------------------------------------------------------------------------
// I2C Address (fixed, per datasheet Section 4.2)
// ---------------------------------------------------------------------------
#define QT1070_ADDR               0x1B

// ---------------------------------------------------------------------------
// Register Map (Table 5-1, datasheet p.15-16)
// ---------------------------------------------------------------------------
#define QT1070_REG_CHIP_ID        0x00  // R:   Chip ID, reads back 0x2E
#define QT1070_REG_FW_VERSION     0x01  // R:   Firmware version (0x15 = v1.5)
#define QT1070_REG_DET_STATUS     0x02  // R:   Detection status
#define QT1070_REG_KEY_STATUS     0x03  // R:   Key touch status (bits 0-6)

// Key signal (16-bit, MSByte first): 2 bytes per key starting at 0x04
#define QT1070_REG_KEY0_SIGNAL_H  0x04
#define QT1070_REG_KEY1_SIGNAL_H  0x06

// Reference data (16-bit, MSByte first): 2 bytes per key starting at 0x12
#define QT1070_REG_KEY0_REF_H     0x12
#define QT1070_REG_KEY1_REF_H     0x14

// Negative threshold per key (R/W), default 20 counts
#define QT1070_REG_NTHR_KEY0      0x20
#define QT1070_REG_NTHR_KEY1      0x21
#define QT1070_REG_NTHR_KEY2      0x22
#define QT1070_REG_NTHR_KEY3      0x23
#define QT1070_REG_NTHR_KEY4      0x24
#define QT1070_REG_NTHR_KEY5      0x25
#define QT1070_REG_NTHR_KEY6      0x26

// Averaging factor / AKS group per key (R/W)
// Bits [7:2] = AVE (valid: 1,2,4,8,16,32), Bits [1:0] = AKS group
#define QT1070_REG_AVE_AKS_KEY0   0x27
#define QT1070_REG_AVE_AKS_KEY1   0x28
#define QT1070_REG_AVE_AKS_KEY2   0x29
#define QT1070_REG_AVE_AKS_KEY3   0x2A
#define QT1070_REG_AVE_AKS_KEY4   0x2B
#define QT1070_REG_AVE_AKS_KEY5   0x2C
#define QT1070_REG_AVE_AKS_KEY6   0x2D

// Detection integrator per key (R/W), default 4, minimum 2
#define QT1070_REG_DI_KEY0        0x2E
#define QT1070_REG_DI_KEY1        0x2F
#define QT1070_REG_DI_KEY2        0x30
#define QT1070_REG_DI_KEY3        0x31
#define QT1070_REG_DI_KEY4        0x32
#define QT1070_REG_DI_KEY5        0x33
#define QT1070_REG_DI_KEY6        0x34

// Global configuration
#define QT1070_REG_FO_MO_GUARD    0x35  // FastOutDI / Max Cal / Guard Channel
#define QT1070_REG_LP_MODE        0x36  // Low Power mode, default 2 (16 ms)
#define QT1070_REG_MAX_ON_DUR     0x37  // Max On Duration, default 180 (28.8s)
#define QT1070_REG_CALIBRATE      0x38  // Write nonzero to force calibration
#define QT1070_REG_RESET          0x39  // Write nonzero to force soft reset

// ---------------------------------------------------------------------------
// Detection Status register bit masks (Address 0x02)
// ---------------------------------------------------------------------------
#define QT1070_CALIBRATE_BIT      0x80  // Set during calibration
#define QT1070_OVERFLOW_BIT       0x40  // Set if acquisition exceeds 8 ms
#define QT1070_TOUCH_BIT          0x01  // Set if any key is in detect

// ---------------------------------------------------------------------------
// Key Status register bit masks (Address 0x03)
// ---------------------------------------------------------------------------
#define QT1070_KEY0_BIT           0x01  // 0000 0001
#define QT1070_KEY1_BIT           0x02  // 0000 0010
                                        // KEY2 = 0x04
                                        // KEY3 = 0x08
                                        // KEY4 = 0x10
                                        // KEY5 = 0x20
#define QT1070_KEY6_BIT           0x40  // 0100 0000

// ---------------------------------------------------------------------------
// GPIO pin masks for PB0 (RESET output) and PB1 (CHANGE input)
// ---------------------------------------------------------------------------
#define QT1070_RESET_PIN          0x01  // PB0
#define QT1070_CHANGE_PIN         0x02  // PB1, active low open-drain

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

// Initialize GPIO, perform hardware reset, wait for calibration, and apply
// sensitivity settings. Call after I2C_Init().
void QT1070_Init(void);

// Read one byte from the specified register
uint8_t QT1070_ReadReg(uint8_t reg);

// Write one byte to the specified register
void QT1070_WriteReg(uint8_t reg, uint8_t data);

// Read chip ID (should return 0x2E on a valid device)
uint8_t QT1070_ReadChipID(void);

// Read detection status byte (CALIBRATE, OVERFLOW, TOUCH flags)
uint8_t QT1070_ReadDetectStatus(void);

// Read key status byte. Bits 0-1 = KEY0/KEY1. Also clears CHANGE line.
uint8_t QT1070_ReadKeyStatus(void);

// Read 16-bit raw signal for key 0 or 1
uint16_t QT1070_ReadKeySignal(uint8_t key);

// Read 16-bit reference value for key 0 or 1
uint16_t QT1070_ReadKeyReference(uint8_t key);

// Returns 1 if CHANGE line (PB1) is asserted (new event pending), else 0
uint8_t QT1070_ChangeAsserted(void);

// Issue a soft reset and wait for recalibration
void QT1070_SoftReset(void);

// Force immediate recalibration of all keys
void QT1070_Calibrate(void);

#endif // QT1070_H
