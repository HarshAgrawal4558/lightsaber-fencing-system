// File **********music.c***********
// Programs to play pre-programmed music and respond to switch inputs
// Spring 2025



#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/SysTickInts.h"
#include "Switch.h"
#include "../inc/TLV5616.h"
#include "music.h"
#include "mailbox.h"
    // write this
    

//-------------- Music_Init ----------------
// activate periodic interrupts and DAC
// Inputs: none
// Outputs: none
// called once
void Music_Init(void){

  
}


// sine table
#define SIZE 32
const uint16_t sineTable[SIZE] = {
2048,2447,2831,3182,3483,3719,3880,3956,
3961,3944,3844,3659,3396,3064,2678,2252,
1805,1355,921,521,168,0,168,521,
921,1355,1805,2252,2678,3064,3396,3659
};

// Mary
uint32_t maryFreq[] = {
  E4, D4, C4, D4,
  E4, E4, E4,
  D4, D4, D4,
  E4, G4, G4
};

uint32_t maryDur[] = {
  250,250,250,250,
  250,250,500,
  250,250,500,
  250,250,500
};

// Mario
uint32_t marioFreq[] = {
  E5, E5, REST, E5, REST,
  C5, E5, REST,
  G5, REST,
  G4,

  C5, REST, G4, REST, E4,
  REST, A4, B4, REST,
  A4, G4,
  E5, G5, A5,
  REST,
  F5, G5,
  REST,
  E5, C5, D5, B4
};

uint32_t marioDur[] = {
  90,90,90,90,90,
  90,90,90,
  180,90,
  250,

  180,40,180,40,180,
  40,180,120,60,
  110,90,
  110,110,160,
  40,
  110,110,
  40,
  110,70,110,200
};

const uint32_t maryLength = sizeof(maryFreq)/sizeof(maryFreq[0]);
const uint32_t marioLength = sizeof(marioFreq)/sizeof(marioFreq[0]);
