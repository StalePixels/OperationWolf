/* The door of the bank of the rules. */
#include <stdint.h>
#include <arch/zxn.h>

#include "rules.h"
#include "game/machine.h"

uint8_t rules_part(uint8_t what, uint16_t n);

static uint16_t chance = 0x2D69;

uint8_t random7(uint8_t where)
{
    uint8_t n = 7;

    (void)where;
    chance ^= frames;
    if (!chance)
        chance = 1;
    do
        chance = chance & 1 ? chance >> 1 ^ 0xB400 : chance >> 1;
    while (--n);
    return (uint8_t)chance & 127;
}

void *rules_run(void *request)
{
    way_t *w = request;

    return (void *)(uint16_t)rules_part(w->what, w->n);
}
