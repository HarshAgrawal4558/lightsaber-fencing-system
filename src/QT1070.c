// File **********QT1070.c***********
// Driver for Atmel AT42QT1070 7-key capacitive touch sensor IC
// Interface: I2C0 (PB2=SCL, PB3=SDA), PB0=RESET (output), PB1=CHANGE (input)
// Reference: Atmel AT42QT1070 Datasheet 9596C-AT42-05/2013
//
// Application: Fencing game hit detection
// KEY0 = Left abdomen electrode
// KEY1 = Right abdomen electrode

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/I2C0.h"
#include "QT1070.h"

// ---------------------------------------------------------------------------
// Local I2C register bit definitions
// ---------------------------------------------------------------------------
#define QT_I2C_MCS_ACK    0x00000008
#define QT_I2C_MCS_STOP   0x00000004
#define QT_I2C_MCS_START  0x00000002
#define QT_I2C_MCS_RUN    0x00000001
#define QT_I2C_MCS_BUSY   0x00000001
#define QT_I2C_MCS_ERROR  0x00000002

// ---------------------------------------------------------------------------
// Private: millisecond busy-wait (assumes 80 MHz bus clock)
// ---------------------------------------------------------------------------
static void QT1070_DelayMs(uint32_t ms){
    volatile uint32_t count;
    for(count = 0; count < ms * 16000; count++){}
}

// ---------------------------------------------------------------------------
// Private: read one register using I2C repeated-start
// ---------------------------------------------------------------------------
static uint8_t QT1070_ReadRegister(uint8_t reg){
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    I2C0_MSA_R = (QT1070_ADDR << 1) & 0xFE;
    I2C0_MDR_R = reg;
    I2C0_MCS_R = QT_I2C_MCS_START | QT_I2C_MCS_RUN;
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    if(I2C0_MCS_R & QT_I2C_MCS_ERROR){
        I2C0_MCS_R = QT_I2C_MCS_STOP;
        return 0xFF;
    }

    I2C0_MSA_R = (QT1070_ADDR << 1) | 0x01;
    I2C0_MCS_R = QT_I2C_MCS_START | QT_I2C_MCS_STOP | QT_I2C_MCS_RUN;
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}

    return (uint8_t)(I2C0_MDR_R & 0xFF);
}

// ---------------------------------------------------------------------------
// Private: read two consecutive registers as a 16-bit value (MSByte first)
// ---------------------------------------------------------------------------
static uint16_t QT1070_ReadRegister16(uint8_t reg){
    uint8_t msb, lsb;

    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    I2C0_MSA_R = (QT1070_ADDR << 1) & 0xFE;
    I2C0_MDR_R = reg;
    I2C0_MCS_R = QT_I2C_MCS_START | QT_I2C_MCS_RUN;
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    if(I2C0_MCS_R & QT_I2C_MCS_ERROR){
        I2C0_MCS_R = QT_I2C_MCS_STOP;
        return 0xFFFF;
    }

    I2C0_MSA_R = (QT1070_ADDR << 1) | 0x01;
    I2C0_MCS_R = QT_I2C_MCS_START | QT_I2C_MCS_ACK | QT_I2C_MCS_RUN;
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    msb = (uint8_t)(I2C0_MDR_R & 0xFF);

    I2C0_MCS_R = QT_I2C_MCS_STOP | QT_I2C_MCS_RUN;
    while(I2C0_MCS_R & QT_I2C_MCS_BUSY){}
    lsb = (uint8_t)(I2C0_MDR_R & 0xFF);

    return (uint16_t)((msb << 8) | lsb);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void QT1070_Init(void){
    // ---- Configure PB0 (RESET output) and PB1 (CHANGE input) ----
    SYSCTL_RCGCGPIO_R |= 0x02;
    while((SYSCTL_PRGPIO_R & 0x02) == 0){}

    GPIO_PORTB_AFSEL_R &= ~(QT1070_RESET_PIN | QT1070_CHANGE_PIN);
    GPIO_PORTB_AMSEL_R &= ~(QT1070_RESET_PIN | QT1070_CHANGE_PIN);
    GPIO_PORTB_DEN_R   |=  (QT1070_RESET_PIN | QT1070_CHANGE_PIN);

    // PB0 = RESET output, drive high initially (inactive)
    GPIO_PORTB_DIR_R  |=  QT1070_RESET_PIN;
    GPIO_PORTB_DATA_R |=  QT1070_RESET_PIN;

    // PB1 = CHANGE input with pull-up (line is active low open-drain)
    GPIO_PORTB_DIR_R &= ~QT1070_CHANGE_PIN;
    GPIO_PORTB_PUR_R |=  QT1070_CHANGE_PIN;

    // ---- Hardware reset pulse (datasheet: minimum 5 us) ----
    GPIO_PORTB_DATA_R &= ~QT1070_RESET_PIN;  // assert RESET low
    QT1070_DelayMs(1);
    GPIO_PORTB_DATA_R |=  QT1070_RESET_PIN;  // release RESET high

    // ---- Wait for calibration to complete (datasheet: TD < 230 ms) ----
    QT1070_DelayMs(50);
    {
        uint32_t timeout = 300;
        while(timeout--){
            uint8_t status = QT1070_ReadRegister(QT1070_REG_DET_STATUS);
            if((status & QT1070_CALIBRATE_BIT) == 0) break;
            QT1070_DelayMs(1);
        }
    }

    // ---- Sensitivity tuning for metal tip contact detection ----
    //
    // Only KEY0 (left electrode) and KEY1 (right electrode) are used.
    // Unused keys are disabled by setting AVE=0 (datasheet S2.3).
    //
    // NTHR=20: default threshold value, tuned for metal tip signal delta.
    //          Increase toward 30 if false triggers occur; decrease toward 10
    //          if the tip is not reliably detected.
    //
    // AVE=4:   moderate averaging for noise rejection without losing the
    //          short-duration metal contact signal.
    //
    // DI=2:    minimum detection integrator for fastest possible response.
    //          A fencing hit is brief so we need immediate confirmation.

    // KEY0 - Left abdomen electrode
    QT1070_WriteReg(QT1070_REG_NTHR_KEY0,    20);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY0, (4 << 2) | 0);  // AVE=4, no AKS
    QT1070_WriteReg(QT1070_REG_DI_KEY0,       2);

    // KEY1 - Right abdomen electrode
    QT1070_WriteReg(QT1070_REG_NTHR_KEY1,    20);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY1, (4 << 2) | 0);  // AVE=4, no AKS
    QT1070_WriteReg(QT1070_REG_DI_KEY1,       2);

    // Disable unused keys KEY2-KEY6 by setting AVE=0
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY2, 0);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY3, 0);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY4, 0);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY5, 0);
    QT1070_WriteReg(QT1070_REG_AVE_AKS_KEY6, 0);

    // ---- Clear any pending CHANGE indication ----
    QT1070_ReadRegister(QT1070_REG_DET_STATUS);
    QT1070_ReadRegister(QT1070_REG_KEY_STATUS);
}

uint8_t QT1070_ReadReg(uint8_t reg){
    return QT1070_ReadRegister(reg);
}

void QT1070_WriteReg(uint8_t reg, uint8_t data){
    I2C_Send2(QT1070_ADDR, reg, data);
}

uint8_t QT1070_ReadChipID(void){
    return QT1070_ReadRegister(QT1070_REG_CHIP_ID);
}

uint8_t QT1070_ReadDetectStatus(void){
    return QT1070_ReadRegister(QT1070_REG_DET_STATUS);
}

uint8_t QT1070_ReadKeyStatus(void){
    return QT1070_ReadRegister(QT1070_REG_KEY_STATUS);
}

uint16_t QT1070_ReadKeySignal(uint8_t key){
    if(key > 6) return 0xFFFF;
    return QT1070_ReadRegister16(QT1070_REG_KEY0_SIGNAL_H + (key * 2));
}

uint16_t QT1070_ReadKeyReference(uint8_t key){
    if(key > 6) return 0xFFFF;
    return QT1070_ReadRegister16(QT1070_REG_KEY0_REF_H + (key * 2));
}

uint8_t QT1070_ChangeAsserted(void){
    return ((GPIO_PORTB_DATA_R & QT1070_CHANGE_PIN) == 0) ? 1 : 0;
}

void QT1070_SoftReset(void){
    QT1070_WriteReg(QT1070_REG_RESET, 0xFF);
    QT1070_DelayMs(50);
    {
        uint32_t timeout = 300;
        while(timeout--){
            uint8_t status = QT1070_ReadRegister(QT1070_REG_DET_STATUS);
            if((status & QT1070_CALIBRATE_BIT) == 0) break;
            QT1070_DelayMs(1);
        }
    }
    QT1070_ReadRegister(QT1070_REG_DET_STATUS);
    QT1070_ReadRegister(QT1070_REG_KEY_STATUS);
}

void QT1070_Calibrate(void){
    QT1070_WriteReg(QT1070_REG_CALIBRATE, 0xFF);
    QT1070_DelayMs(10);
    {
        uint32_t timeout = 300;
        while(timeout--){
            uint8_t status = QT1070_ReadRegister(QT1070_REG_DET_STATUS);
            if((status & QT1070_CALIBRATE_BIT) == 0) break;
            QT1070_DelayMs(1);
        }
    }
}
