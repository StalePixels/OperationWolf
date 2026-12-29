/* The twelve best scores: the original's table, in RAM. */
#include <stdint.h>
#include <string.h>

#include "game/machine.h"
#include "rules/rules.h"
#include "view/view.h"
#include "flow.h"

#define TABLE    0x7D46             /* 12 of 7 bytes: 4 letters, 6 digits */
#define HEADING  0x7D37
#define COLOURS  0x7D9B             /* of the 12 lines */
#define ENTER    0x7B8D
#define N_BEST   12

typedef struct {
    char name[4];                   /* bit 7 at the last */
    uint8_t score[3];
} best_t;

static best_t best_body[N_BEST];
static best_t *const best = best_body;

void scores_new(void)
{
    uint8_t *p = (uint8_t *)best, n;

    for (n = 0; n != sizeof best_body; ++n)
        *p++ = orig_byte(TABLE + n);
}

static void put(uint8_t row, uint8_t col, uint8_t colour)
{
    text_row = row;
    text_col = col;
    text_look = LOOK_TALL;
    text_colour = colour;
    view_do(VIEW_TEXT, OWN_TEXT);
}

static void table(void)
{
    uint8_t n, row, col, c, k;

    clear_all();
    text_row = 23;
    text_col = 4;
    text_look = LOOK_SMALL;
    text_colour = orig_byte(0x5CE8) & 7;
    view_do(VIEW_TEXT, 0x5CE9);
    text_row = 0;
    text_col = 8;
    text_look = LOOK_TALL;
    text_colour = 7;
    view_do(VIEW_TEXT, HEADING);
    for (n = 0; n != N_BEST; ++n) {
        row = 4 + (n % 6) * 3;
        col = n < 6 ? 0 : 17;
        c = orig_byte(COLOURS + n) & 7;
        own_text[0] = '0' + (n + 1) % 10;
        own_text[1] = '.' | 0x80;
        put(row, col, c);
        if (n >= 9) {
            own_text[0] = '1' | 0x80;
            put(row, 16, c);
        }
        memcpy(own_text, best[n].name, 4);
        put(row, col + 3, c);
        for (k = 0; k != 6; ++k)
            own_text[k] = '0' + (k & 1 ? best[n].score[k >> 1] & 15 : best[n].score[k >> 1] >> 4);
        own_text[5] |= 0x80;
        put(row, col + 9, c);
    }
    key_wait();
    clear_all();
}

/* Left and right change a letter, fire takes it. The mouse goes through the letters with its
 * place, and its button takes one. */
static void name_get(char *to)
{
    uint8_t n = 0, c, k, held = 1, old_x = mouse_x;
    char *p = to;

    for (n = 0; n != 4; ++n)
        to[n] = '!';
    to[3] |= 0x80;
    n = 0;
    while (n != 4) {
        k = controls();
        c = *p & 0x7F;
        if (mouse_on) {
            if (mouse_x != old_x) {
                old_x = mouse_x;
                c = ' ' + (uint8_t)(((uint16_t)old_x * 82) >> 8);
            }
        } else {
            if (k & C_LEFT)
                c = c == ' ' ? 'Z' : c - 1;
            if (k & C_RIGHT)
                c = c == 'Z' ? ' ' : c + 1;
        }
        *p = c | (n == 3 ? 0x80 : 0);
        memcpy(own_text, to, 4);
        put(17, 14, (frames & 6) + 1);
        if (k & C_FIRE) {
            if (!held) {
                ++n;
                ++p;
            }
            held = 1;
        } else
            held = 0;
        wait_50(3);
    }
}

void scores_end(void)
{
    uint8_t n = 0, k;

    while (n != N_BEST) {
        k = 0;
        while (k != 3 && game.score[k] == best[n].score[k])
            ++k;
        if (k != 3 && game.score[k] > best[n].score[k])
            break;
        ++n;
    }
    if (n != N_BEST) {
        header();
        text_row = 7;
        text_col = 7;
        text_look = LOOK_TALL;
        text_colour = 7;
        view_do(VIEW_TEXT, ENTER);
        for (k = N_BEST - 1; k != n; --k)
            best[k] = best[k - 1];
        name_get(best[n].name);
        memcpy(best[n].score, game.score, 3);
    }
    table();
}
