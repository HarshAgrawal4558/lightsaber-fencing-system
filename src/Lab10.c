// ============================================================
//  Lab10_Main.c  —  TM4C123  Fencing Hit Detection
//
//  Reads KEY0 (left) and KEY1 (right) signal and reference
//  values from the QT1070 at 10 Hz.
//
//  State machine:
//    GAME_IDLE   — waiting for 'S' from ESP via UART5
//    GAME_ACTIVE — hit detection running; ends on hit or 'E'
//
//  Hit detection:
//    delta_squared = (ref - sig)^2 > HIT_THRESHOLD_SQ
//    On hit: send 'E' out UART5 TX -> ESP -> MQTT broker
//            play round-end sound, go to GAME_IDLE
//
//  UART5 RX messages from ESP (broker broadcast):
//    'S' — round start  -> play 3 start pulses, go GAME_ACTIVE
//    'E' — round end    -> play round-end sound, go GAME_IDLE
//                          (sent by broker to both players;
//                           the losing player's TM4C also sends 'E'
//                           out TX when it locally detects a hit)
//
//  Hardware:
//    PB2  - SCL  (I2C0 clock)
//    PB3  - SDA  (I2C0 data)
//    PB0  - RESET output to QT1070
//    PB1  - CHANGE input from QT1070  (not used)
//    PA0  - UART0 RX  (debug terminal)
//    PA1  - UART0 TX  (debug terminal)
//    PE4  - UART5 RX  <- ESP32 TX  ('S' / 'E' from broker)
//    PE5  - UART5 TX  -> ESP32 RX  ('E' hit report to broker)
// ============================================================

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Clock.h"
#include "../inc/I2C0.h"
#include "../inc/UART.h"
#include "../inc/UART5.h"
#include "QT1070.h"
#include "DAC.h"
#include "music.h"

// ---------------------------------------------------------------------------
// Hit detection threshold
// delta = ref - sig  (touch reduces signal on QT1070)
// We use delta^2 so the sign doesn't matter.
// 300^2 = 90000
// ---------------------------------------------------------------------------
#define HIT_THRESHOLD_SQ   10000UL   // 300^2

// ---------------------------------------------------------------------------
// Game state machine
// ---------------------------------------------------------------------------
typedef enum { GAME_IDLE, GAME_ACTIVE } GameState_t;
static GameState_t gameState = GAME_IDLE;

// ---------------------------------------------------------------------------
// Sine-based note player (busy-wait, no timer interrupt needed)
//
// At 80 MHz, cycles per sine-table step for frequency f:
//   cycles_per_step = 80,000,000 / (f * SIZE)
// where SIZE = 32 samples per period (music.h).
// ---------------------------------------------------------------------------
static void Speaker_PlayNote(uint32_t freq_hz, uint32_t dur_ms)
{
    if (freq_hz == 0) {
        dac_output(2048);
        volatile uint32_t t;
        for (t = 0; t < dur_ms * 80000; t++) {}
        return;
    }

    uint32_t cycles_per_step = 80000000 / (freq_hz * SIZE);
    uint32_t total_steps     = (freq_hz * SIZE * dur_ms) / 1000;

    uint32_t step, i;
    for (step = 0; step < total_steps; step++) {
        i = step % SIZE;
        dac_output(sineTable[i]);
        volatile uint32_t c = (cycles_per_step > 20) ? cycles_per_step - 20 : 0;
        while (c--) {}
    }
    dac_output(2048);   // return to mid-scale silence
}

// ---------------------------------------------------------------------------
// PlayGameStartPulses — 3 short G4 pulses, called on 'S' received.
// ---------------------------------------------------------------------------
static void PlayGameStartPulses(void)
{
    UART_OutString("[GAME] Round start — playing 3 pulses\r\n");

    Speaker_PlayNote(G4,   120);
    Speaker_PlayNote(REST,  80);
    Speaker_PlayNote(G4,   120);
    Speaker_PlayNote(REST,  80);
    Speaker_PlayNote(G4,   120);

    dac_output(2048);
}

// ---------------------------------------------------------------------------
// PlayRoundEndSound — descending two-tone, called on hit or 'E' received.
// ---------------------------------------------------------------------------
static void PlayRoundEndSound(void)
{
    Speaker_PlayNote(E5,   180);
    //Speaker_PlayNote(REST,  60);
    //Speaker_PlayNote(C4,   350);

    dac_output(2048);
}

// ---------------------------------------------------------------------------
// HandleRoundEnd — shared logic for local hit and broker 'E' message.
//   sendE=1 : locally detected hit, transmit 'E' to broker via UART5 TX
//   sendE=0 : 'E' arrived from broker, do not re-transmit
// ---------------------------------------------------------------------------
static void HandleRoundEnd(uint8_t sendE)
{
    if (sendE) {
        UART5_OutChar('E');
        UART_OutString("[HIT ] Local hit detected — sent 'E' to broker\r\n");
    } else {
        UART_OutString("[END ] Round-end 'E' received from broker\r\n");
    }

    PlayRoundEndSound();
    gameState = GAME_IDLE;
    UART_OutString("[IDLE] Waiting for next round ('S')...\r\n\r\n");
}

// ---------------------------------------------------------------------------
// ESP32_SendData — defined in ESP32.c (or wherever your UART5 helpers live).
// Declaration here so this file compiles without pulling in a header.
// ---------------------------------------------------------------------------
void ESP32_SendData(uint16_t lref, uint16_t rref,
                    uint16_t lsig, uint16_t rsig,
                    uint32_t lhit, uint32_t rhit);

// ---------------------------------------------------------------------------
// Timing  —  SysTick-based 100 ms gate
// ---------------------------------------------------------------------------
#define STREAM_INTERVAL_MS  100

static volatile uint32_t g_ms = 0;

static void UpdateMs(void)
{
    if ((NVIC_ST_CTRL_R & 0x00010000) != 0) {
        g_ms++;
    }
}

static uint32_t GetMs(void)
{
    return g_ms;
}

// ---------------------------------------------------------------------------
// UART0 helpers
// ---------------------------------------------------------------------------
static void PrintDec(uint32_t val)
{
    char buf[10];
    uint8_t i = 0;
    if (val == 0) { UART_OutChar('0'); return; }
    while (val > 0) { buf[i++] = '0' + (val % 10); val /= 10; }
    while (i > 0)   { UART_OutChar(buf[--i]); }
}

static void PrintHex8(uint8_t val)
{
    const char hex[] = "0123456789ABCDEF";
    UART_OutChar('0'); UART_OutChar('x');
    UART_OutChar(hex[(val >> 4) & 0xF]);
    UART_OutChar(hex[val & 0xF]);
}

// Fixed-width 4-digit decimal with space padding — keeps columns aligned.
static void PrintDec4(uint16_t val)
{
    UART_OutChar(val >= 1000 ? '0' + (val / 1000)        : ' ');
    UART_OutChar(val >=  100 ? '0' + ((val /  100) % 10) : ' ');
    UART_OutChar(val >=   10 ? '0' + ((val /   10) % 10) : ' ');
    UART_OutChar(              '0' + (val           % 10)      );
}

// ---------------------------------------------------------------------------
// UART0 human-readable signal line — shows delta^2 and current state
// ---------------------------------------------------------------------------
static void PrintSignals(uint16_t sigL, uint16_t refL,
                         uint16_t sigR, uint16_t refR)
{
    int32_t dL = (int32_t)refL - (int32_t)sigL;
    int32_t dR = (int32_t)refR - (int32_t)sigR;

    UART_OutString("LEFT: sig=");      PrintDec4(sigL);
    UART_OutString(" ref=");           PrintDec4(refL);
    UART_OutString(" dSq=");           PrintDec((uint32_t)(dL * dL));
    UART_OutString(" | RIGHT: sig=");  PrintDec4(sigR);
    UART_OutString(" ref=");           PrintDec4(refR);
    UART_OutString(" dSq=");           PrintDec((uint32_t)(dR * dR));
    UART_OutString(gameState == GAME_ACTIVE ? "  [ACTIVE]\r\n" : "  [IDLE]\r\n");
}

// ---------------------------------------------------------------------------
// Startup diagnostics  (UART0 only)
// ---------------------------------------------------------------------------
static void RunDiagnostics(void)
{
    uint8_t  chipID, fwVer, detStatus;
    uint16_t sig0, ref0, sig1, ref1;

    UART_OutString("\r\n========================================\r\n");
    UART_OutString("   Fencing Hit Detection System\r\n");
    UART_OutString("   EE445L Spring 2025\r\n");
    UART_OutString("========================================\r\n\r\n");

    chipID = QT1070_ReadChipID();
    UART_OutString("QT1070 Chip ID  : ");
    PrintHex8(chipID);
    UART_OutString(chipID == 0x2E ? "  [OK]\r\n" : "  [FAIL - check I2C wiring]\r\n");

    fwVer = QT1070_ReadReg(QT1070_REG_FW_VERSION);
    UART_OutString("Firmware Version: ");
    PrintHex8(fwVer);
    UART_OutString("\r\n");

    detStatus = QT1070_ReadDetectStatus();
    UART_OutString("Detection Status: ");
    PrintHex8(detStatus);
    if (detStatus & QT1070_CALIBRATE_BIT) UART_OutString(" [CALIBRATING]");
    if (detStatus & QT1070_OVERFLOW_BIT)  UART_OutString(" [OVERFLOW]");
    UART_OutString("\r\n\r\n");

    sig0 = QT1070_ReadKeySignal(0);     ref0 = QT1070_ReadKeyReference(0);
    sig1 = QT1070_ReadKeySignal(1);     ref1 = QT1070_ReadKeyReference(1);

    UART_OutString("Electrode Baselines:\r\n");
    UART_OutString("  Left  (KEY0): Signal="); PrintDec(sig0);
    UART_OutString("  Ref=");                  PrintDec(ref0); UART_OutString("\r\n");
    UART_OutString("  Right (KEY1): Signal="); PrintDec(sig1);
    UART_OutString("  Ref=");                  PrintDec(ref1); UART_OutString("\r\n\r\n");

    UART_OutString("Streaming at 10 Hz  (100 ms interval)\r\n");
    UART_OutString("  UART5 RX: 'S' = round start, 'E' = round end\r\n");
    UART_OutString("  UART5 TX: 'E' sent on local hit detection\r\n");
    UART_OutString("Hit threshold   : delta^2 > ");
    PrintDec(HIT_THRESHOLD_SQ);
    UART_OutString("  (|delta| > 300)\r\n");
    UART_OutString("State           : IDLE — waiting for 'S'\r\n");
    UART_OutString("----------------------------------------\r\n\r\n");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main(void)
{
    Clock_InitFastest();    // 80 MHz
    UART_Init();            // UART0  115200 baud  PA0/PA1
    UART5_Init();           // UART5  9600 baud    PE4/PE5
    I2C_Init();             // I2C0   100 kHz      PB2/PB3
    dac_init();             // SSI1 DAC on Port D

    // SysTick — 1 ms period, no interrupt
    NVIC_ST_CTRL_R    = 0;
    NVIC_ST_RELOAD_R  = 80000 - 1;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R    = 0x05;

    QT1070_Init();
    RunDiagnostics();

    uint32_t lastSendMs = 0;

    while (1) {
        UpdateMs();

        // --------------------------------------------------------------------
        // Poll UART5 RX for broker commands ('S' or 'E')
        // UART5_FR bit 4 (RXFE) = 0 when a byte is waiting
        // --------------------------------------------------------------------
        if ((UART5_FR_R & 0x10) == 0) {
            char c = (char)(UART5_DR_R & 0xFF);

            if (c == 'S') {
                gameState = GAME_ACTIVE;
                //PlayGameStartPulses();
                UART_OutString("[ACTIVE] Round started — hit detection ON\r\n\r\n");
                lastSendMs = GetMs();   // reset stream timer for clean first packet
            }
            else if (c == 'E') {
                // Broker broadcast: round is over (could be our own hit echoed
                // back, or the other player's hit)
                if (gameState == GAME_ACTIVE) {
                    HandleRoundEnd(0);  // don't re-send 'E'
                }
                // Already IDLE — ignore duplicate 'E'
            }
        }

        // --------------------------------------------------------------------
        // 10 Hz sensor poll
        // --------------------------------------------------------------------
        if ((GetMs() - lastSendMs) >= STREAM_INTERVAL_MS) {
            lastSendMs = GetMs();

            uint16_t sigL = QT1070_ReadKeySignal(0);
            uint16_t refL = QT1070_ReadKeyReference(0);
            uint16_t sigR = QT1070_ReadKeySignal(1);
            uint16_t refR = QT1070_ReadKeyReference(1);

            int32_t  dL   = (int32_t)refL - (int32_t)sigL;
            int32_t  dR   = (int32_t)refR - (int32_t)sigR;
            uint32_t dLsq = (uint32_t)(dL * dL);
            uint32_t dRsq = (uint32_t)(dR * dR);

            // Stream to ESP (LHIT/RHIT reflect live delta for dashboard use)
            ESP32_SendData(refL, refR, sigL, sigR,
                           (dLsq > HIT_THRESHOLD_SQ) ? 1 : 0,
                           (dRsq > HIT_THRESHOLD_SQ) ? 1 : 0);

            // Human-readable debug line
            PrintSignals(sigL, refL, sigR, refR);

            // Hit detection — only when a round is active
            if (gameState == GAME_ACTIVE) {
                if (dLsq > HIT_THRESHOLD_SQ) {
                    UART_OutString("[HIT ] LEFT  electrode (KEY0) — dSq=");
                    PrintDec(dLsq);
                    UART_OutString("\r\n");
                    HandleRoundEnd(1);  // send 'E' to broker
                }
                else if (dRsq > HIT_THRESHOLD_SQ) {
                    UART_OutString("[HIT ] RIGHT electrode (KEY1) — dSq=");
                    PrintDec(dRsq);
                    UART_OutString("\r\n");
                    HandleRoundEnd(1);  // send 'E' to broker
                }
            }
        }
    }
}
