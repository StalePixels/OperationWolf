/* Main memory: the ways to the banks. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"

void *view_run(void *request);
void *rules_run(void *request);

static way_t way;

/* What the banks share. */
uint8_t text_row, text_col, text_look, text_colour;
box_t box;
char own_text[8];
uint8_t empty_tiles[52];
volatile uint16_t passes, pictures, late_pictures, slots_short;
uint16_t camera;

void view_do(uint8_t what, uint16_t n)
{
    way.what = what;
    way.n = n;
    sp_far16_ptr(view_run, &way, SP_BANK16(BANK_VIEW));
}

uint8_t rules_do(uint8_t what, uint16_t n)
{
    way.what = what;
    way.n = n;
    return (uint8_t)(uint16_t)sp_far16_ptr(rules_run, &way, SP_BANK16(BANK_RULES));
}
