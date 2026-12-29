/* The way of the game: title, menu, stages, ends, the best scores. */
#ifndef FLOW_H
#define FLOW_H

#include <stdint.h>

void *flow_run(void);               /* never returns */

/* load.c */
uint8_t load_all(void);             /* 0 when the card failed */
void load_stage(void);              /* the rules' part of the bank of game.stage */

/* scores.c */
void scores_new(void);              /* once: the original's table */
void scores_end(void);              /* a game is over: the name, and the table */

/* flow.c */
void header(void);
void clear_all(void);

#endif
