/* The rules of the game: they change this state and never draw. A pass of the rules is three
 * frames of 1/50 second, as in the original. docs/map.md describes each rule. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define PASS_FRAMES 3
#define N_OBJ       16
#define GONE        0xFF
#define MAX_DAMAGE  0x1A
#define CLIP        0x20            /* bullets in a magazine */

/* What the player holds down. */
#define C_UP      0x01
#define C_DOWN    0x02
#define C_LEFT    0x04
#define C_RIGHT   0x08
#define C_FIRE    0x10
#define C_GRENADE 0x20

#ifdef HOST
#pragma pack(1)                     /* as on the Next: no gaps */
#endif

/* One thing of the 16. The order is the original's, and its records fill it. */
typedef struct {
    uint8_t frame;                  /* its sprite, or GONE */
    uint8_t x, y;                   /* 2 pixels, and 1 pixel; the play area starts at 24, 32 */
    uint8_t dx, dy;                 /* for each pass */
    uint8_t time;                   /* passes until the script goes on */
    uint8_t next;                   /* the record it becomes when it is hit. 0xFF: nothing */
    uint16_t script;                /* address in the stage's bank */
    uint8_t group;                  /* parts of one thing have the same. 0: none */
    uint8_t turns;                  /* the frame changes at each pass */
    uint8_t plane;                  /* 1 is the nearest, 6 the farthest */
    uint8_t hits;                   /* that it still takes. From 0x80 on it does not move */
    uint8_t harm;                   /* what its fire adds */
    uint8_t fires;
    uint8_t spare;
} obj_t;
#ifdef HOST
#pragma pack()
#endif

typedef struct {
    uint8_t score[3];               /* decimal, the highest digits first */
    uint8_t stage;                  /* 0 to 5 */
    uint8_t hostages;               /* saved in this stage */
    uint8_t continued;
    uint8_t left[4];                /* decimal: the seconds of CONTINUE, then men, helicopters or boats, cars */
    uint8_t grenades, magazines, power, damage;
    uint8_t fire_sum;               /* 9AC4: a carry of it is one damage */
    uint8_t got_drink, got_blast, got_magazine;
    uint8_t clock, late;            /* steps of the map: 0 to 255, then late is 1 */
    uint8_t wave;                   /* 9ACA */
    uint8_t group, type, relief;    /* 9ACB to 9ACD */
    uint8_t bullets;
    uint8_t sight_x, sight_y;       /* in columns and rows of 8 pixels, from the original's corner */
    uint8_t sight_hit;              /* counts down from 6 after a hit */
    uint8_t phase, map;             /* 8 phases of 2 pixels, and the column of the map */
    uint8_t pace, check, trigger, beat, held, men_from, harm_heard, asked;
    uint8_t loud, loud_time;        /* the effect that plays, or 0xFF, and its passes */
} game_t;

extern obj_t objs[N_OBJ];
extern game_t game;

/* 0xDE00 to 0xE80F of the stage's bank, and its last 64 bytes. */
#define LEV_FIRST 0xDE00
#define LEV_SIZE  0x0A10
#define END_FIRST 0xFFC0
extern uint8_t lev[LEV_SIZE], lev_end[64];

/* 8 rows of 16 bytes of the stage's bank: row n is at the scores, FFF3, + ((0xE0 + n) << 8). */
#define ODD_FIRST 0xE0
extern uint8_t odd_scores[128];

/* The mouse: it has a sight of its own, in pixels of the play area. */
extern uint8_t mouse_on;
extern uint8_t mouse_x, mouse_y;    /* 0 to 183, 0 to 159 */

/* The first and the last byte of each effect of the original. */
extern uint8_t sound_time[16], sound_last[16];

/* The effects that begin in this pass, in order. */
extern uint8_t sounds[16], n_sounds;

/* What a pass can end with. */
#define END_NONE  0
#define END_STAGE 1                 /* no enemy is left */
#define END_DEAD  2

/* The parts of the bank, for rules_do. */
#define RULES_NEW   0               /* a new game */
#define RULES_ARM   1               /* bullets, grenades and magazines as at the start */
#define RULES_STAGE 2               /* the start of game.stage, with lev and lev_end loaded */
#define RULES_PASS  3               /* n: C_ bits. Returns END_ */
#define RULES_SCORE 4               /* adds n, decimal */
#define RULES_AGAIN 5               /* what a player who goes on gets */
uint8_t rules_do(uint8_t what, uint16_t n);

/* 0 to 127. `where` is one of the places that take a random number. */
#define R_HIT    0
#define R_SPAWN  1
#define R_GIFT   2
uint8_t random7(uint8_t where);

#endif
