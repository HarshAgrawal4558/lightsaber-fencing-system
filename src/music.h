// File **********music.h***********
// Lab 5
// Programs to play pre-programmed music and respond to switch
// inputs.
// EE445L Spring 2025


//-------------- Music_Init ----------------
// activate SysTick, Timer0 and Timer1 periodic interrupts,
// and DAC
// Inputs: none
// Outputs: none
// called once
void Music_Init(void);

#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

#define SIZE 32
extern const uint32_t maryLength;
extern const uint32_t marioLength;

// Octave 4
#define C4  262
#define D4  294
#define E4  330
#define F4  349
#define G4  392
#define A4  440
#define B4  494

// Octave 5
#define C5  523
#define D5  587
#define E5  659
#define F5  698
#define G5  784
#define A5  880

#define REST 0

extern uint32_t maryFreq[];
extern uint32_t maryDur[];
extern uint32_t marioFreq[];
extern uint32_t marioDur[];

extern const uint16_t sineTable[SIZE];

#endif
