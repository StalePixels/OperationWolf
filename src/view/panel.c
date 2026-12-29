/* The panel: 9 columns at the right. Its tiles are the original's picture, its colours ours. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"

#define PICTURE 0x8000              /* 192 rows of 9 bytes, then 24 rows of 9 colours */
#define COLOURS 0x86C0
#define LEFT    23

#define C_TIP    8
#define C_CASE   9
#define C_BOMB   10
#define C_BLOCK  11
#define C_LIT    12                 /* and 13 */
#define C_FIRED  14
#define C_BOX    15

/* 8x8 pixels of the original: `across` shades from left to right, for things. */
static void tile_make(uint8_t *to, const uint8_t *from, uint8_t across)
{
    uint8_t y, x, b, v, w;

    for (y = 1; y != 9; ++y) {
        b = *from++;
        for (x = 1; x != 9; x += 2) {
            v = b & 0x80 ? across ? x : y : 0;
            w = b & 0x40 ? across ? x + 1 : y : 0;
            *to++ = v << 4 | w;
            b <<= 2;
        }
    }
}

static uint8_t bits_of[8];

static void bits_get(uint16_t a, uint8_t step)
{
    uint8_t n;

    for (n = 0; n != 8; ++n, a += step)
        bits_of[n] = orig_byte(a);
}

void panel_make(void)
{
    uint8_t r, c, y, *t;

    for (r = 0; r != ROWS_ALL; ++r)
        for (c = 0; c != 9; ++c) {
            bits_get(PICTURE + (uint16_t)r * 72 + c, 9);
            t = tile_at(TILE_PANEL + r * 9 + c);
            if (c && (r == 2 || r == 3) && c < 3) {     /* the magazine: dark on light */
                for (y = 0; y != 8; ++y)
                    bits_of[y] = ~bits_of[y];
                tile_make(t, bits_of, 0);
                for (y = 0; y != 32; ++y) {
                    if (!(t[y] & 0xF0))
                        t[y] |= 0x10;
                    else
                        t[y] = (t[y] & 0x0F) | (((t[y] >> 4) + (r == 3 ? 9 : 1)) >> 1 << 4);
                    if (!(t[y] & 0x0F))
                        t[y] |= 0x01;
                    else
                        t[y] = (t[y] & 0xF0) | (((t[y] & 0x0F) + (r == 3 ? 9 : 1)) >> 1);
                }
            } else
                tile_make(t, bits_of, c && r >= 4 && r <= 14);
        }
}

void panel_draw(void)
{
    uint8_t r, c, k;

    for (r = 0; r != ROWS_ALL; ++r)
        for (c = 0; c != 9; ++c) {
            k = orig_byte(COLOURS + (uint16_t)r * 9 + c) & 7;
            if (!c)
                k = C_BLOCK;
            else if (c < 3 && (r == 2 || r == 3))
                k = C_BOX;
            cell(r, LEFT + c, TILE_PANEL + r * 9 + c, k);
        }
    panel_counts();
}

/* The two kinds of machine that this stage counts, and the pictures of each. */
void panel_stage(void)
{
    uint16_t head = *(uint16_t *)&lev_end[0x37], a;
    uint8_t n, c, *t;

    for (n = 0; n != 2; ++n) {
        t = tile_at(TILE_PANEL + 19 * 9 + 4 + n * 3);
        a = head + 6 + (n << 1);
        a = orig_byte(a) | (uint16_t)orig_byte(a + 1) << 8;
        for (c = 0; c != 2; ++c, t += 32) {
            for (head = 0; head != 8; ++head)
                bits_of[head] = a ? orig_byte(a + c + (head << 1)) : 0;
            tile_make(t, bits_of, 0);
        }
        head = *(uint16_t *)&lev_end[0x37];
    }
}

static void digits(uint8_t row, uint8_t col, uint8_t v)
{
    cell(row, col, TILE_SMALL + '0' - ' ' + (v >> 4), 7);
    cell(row, col + 1, TILE_SMALL + '0' - ' ' + (v & 15), 7);
}

static void tall(uint8_t row, uint8_t col, uint8_t v)
{
    uint16_t t = TILE_TALL + (('0' - ' ' + v) << 1);

    cell(row, col, t, 7);
    cell(row + 1, col, t + 1, 7);
}

static uint8_t blink, lit = C_LIT;

void panel_counts(void)
{
    uint8_t n, r, c, k;

    digits(1, 25, game.score[0]);
    digits(1, 27, game.score[1]);
    digits(1, 29, game.score[2]);
    digits(18, 24, game.left[1]);
    digits(18, 27, game.left[2]);
    digits(18, 30, game.left[3]);
    tall(2, 28, game.magazines);
    tall(21, 29, game.hostages);

    k = game.bullets;
    n = 0;
    for (r = 4; r != 12; r += 2)
        for (c = 24; c != 32; ++c, ++n) {
            cell_colour(r, c, n < k ? game.power ? 8 + ((uint8_t)(frames ^ c) & 1) : C_TIP : C_FIRED);
            cell_colour(r + 1, c, n < k ? C_CASE : C_FIRED);
        }
    k = game.grenades;
    for (c = 0; c != 5; ++c)
        for (r = 12; r != 15; ++r)
            cell_colour(r, 25 + c, c < k ? C_BOMB : C_FIRED);

    k = game.damage;
    if (k) {
        if (++blink >= (uint8_t)(0x19 - k)) {
            blink = 0xFF;
            lit = lit == C_LIT ? C_LIT + 1 : C_LIT;
        }
        for (c = 24; c != 31; ++c)
            cell_colour(23, c, lit == C_LIT ? 2 : 6);
    }
    for (r = 0; r != ROWS_ALL; ++r)
        cell_colour(23 - r, LEFT, r < k ? lit : C_BLOCK);
}
