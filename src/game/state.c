/* What the rules change and everybody reads. */
#include <stdint.h>

#include "rules/rules.h"

obj_t objs[N_OBJ];
game_t game;
uint8_t lev[LEV_SIZE], lev_end[64], odd_scores[128];
uint8_t mouse_on, mouse_x, mouse_y;
uint8_t sounds[16], n_sounds, sound_time[16], sound_last[16];
