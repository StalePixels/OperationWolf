/* The original's tunes and effects, from its own data, for the first AY. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

/* The tunes: places in the table at AF79. */
#define TUNE_DONE   0               /* a stage is done */
#define TUNE_START  7
#define TUNE_MENU   14
#define TUNE_DEAD   21

/* 0xA000 to 0xBFFF of the original has all of it. The caller maps it here. */
#ifdef HOST
extern uint8_t *tune_data;
#define SND(a) tune_data[(uint16_t)(a)]
#else
#define SND(a) (*(const uint8_t *)((a) - 0xA000))
#endif

extern uint8_t ay[14];              /* the registers, after each step. 12 and 13 change with an effect only */
extern uint8_t ay_shape;            /* 1: an effect has begun, so 12 and 13 go to the AY */
extern volatile uint8_t tune_on;

void tune_reset(void);
void tune_start(uint8_t n);
void effect_start(uint8_t n);
void tune_step(void);

#endif
