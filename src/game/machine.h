/* What is always there: time, the interrupt, sound, controls. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

#include "spooge.h"
#include "input/input.h"

/* Time is in 1/300 second: a frame is 6 at 50 Hz and 5 at 60 Hz. */
#define TICKS_50   6
#define TICKS_PASS 18               /* a pass of the rules is 3 frames of 1/50 second */

extern volatile uint16_t ticks;
extern volatile uint8_t frames;
extern uint8_t frame_ticks;
extern orig_read_t request;

void machine_on(void);
void frame_wait(void);
uint16_t ticks_now(void);
void wait_50(uint8_t n);            /* n of 1/50 second */

/* A tune: the interrupt plays it. An effect of a pass: sound_pass, once in each pass. */
void music(uint8_t n);
void music_off(void);
uint8_t music_plays(void);
void sound_pass(void);

/* The controls: a port and the bits of each, in the order of the C_ bits of rules.h. */
typedef struct {
    uint8_t row, bits;              /* the row of the keyboard, or 0 for the joystick */
} key_t;
#define CONTROLS 6
extern key_t keys_of[CONTROLS];
extern sp_mouse_t mouse;
extern uint8_t skip_key;            /* 1 when the letters of the cheat were down */

uint8_t controls(void);             /* C_ bits. With the mouse, it moves the sight too */
uint8_t key_any(void);              /* a key, or a button of the mouse when it is the control */
uint8_t key_down(uint8_t row, uint8_t bits);
void key_wait(void);                /* all up, then one down */
void keys_up(void);

/* What main memory gives a bank. */
typedef struct {
    uint8_t what;
    uint16_t n;
} way_t;

/* A byte of the original. From 0xDE00 on it is of the stage that is loaded. Changes slot 0. */
uint8_t orig_byte(uint16_t a);

#endif
