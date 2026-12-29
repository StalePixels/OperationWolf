/* The tilemap: 40x32 cells at 0x4000, and 432 tiles of 32 bytes from 0x4A00 on. The screen of the
 * original starts at row 4, column 4. A cell has the original's colour, 0 to 7, as its palette. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"
#include "view/inside.h"

#define LETTERS 0x89F6              /* 8 bytes for each, from the space on */
#define MAP     ((uint8_t *)0x4000)

uint8_t *tile_at(uint16_t n)
{
    return (uint8_t *)(0x4A00 + (n << 5));
}

/* A row of 8 pixels: `ink` where the letter is. */
static void pixels(uint8_t *to, uint8_t bits, uint8_t ink)
{
    uint8_t n;

    for (n = 4; n; --n) {
        *to++ = (bits & 0x80 ? ink << 4 : 0) | (bits & 0x40 ? ink : 0);
        bits <<= 2;
    }
}

void letters_make(void)
{
    uint8_t n, y, b;
    uint8_t *small = tile_at(TILE_SMALL), *tall = tile_at(TILE_TALL);
    uint16_t a = LETTERS;

    for (n = N_LETTERS; n; --n)
        for (y = 0; y != 8; ++y) {
            b = orig_byte(a++);
            pixels(small, y == 7 ? 0 : b, y + 1);
            pixels(tall, b, y + 1);
            pixels(tall + 4, b, y + 1);
            small += 4;
            tall += 8;
        }
}

static uint8_t *cell_at(uint8_t row, uint8_t col)
{
    return MAP + (((uint16_t)(row + 4) * 40 + col + 4) << 1);
}

void cell(uint8_t row, uint8_t col, uint16_t tile, uint8_t colour)
{
    uint8_t *p = cell_at(row, col);

    p[0] = (uint8_t)tile;
    p[1] = colour << 4 | (uint8_t)(tile >> 8);
}

void cell_colour(uint8_t row, uint8_t col, uint8_t colour)
{
    uint8_t *p = cell_at(row, col) + 1;

    *p = (*p & 1) | colour << 4;
}

void box_paint(uint8_t colour)
{
    uint8_t r, c;

    for (r = box.high; r; --r)
        for (c = box.wide; c; --c)
            cell_colour(box.row + r - 1, box.col + c - 1, colour);
}

void box_clear(void)
{
    uint8_t r, c;

    for (r = box.high; r; --r)
        for (c = box.wide; c; --c)
            cell(box.row + r - 1, box.col + c - 1, TILE_SMALL, 0);
}

static uint8_t letter(uint16_t a)
{
    return a < 0x4000 ? (uint8_t)own_text[a - OWN_TEXT] : orig_byte(a);
}

/* '[' goes to the next row, '\' n goes n to the right, ']' n takes colour n. Bit 7 ends it. */
void text_print(uint16_t a)
{
    uint8_t c, t, col = text_col, start = text_col;

    do {
        c = letter(a++);
        switch (c) {
        case '[':
            ++text_row;
            col = start;
            continue;
        case '\\':
            col += letter(a++);
            continue;
        case ']':
            text_colour = letter(a++);
            continue;
        }
        t = (c & 0x7F) - ' ';
        if (t >= N_LETTERS)
            t = 0;
        if (col < 32) {
            if (text_look) {
                cell(text_row, col, TILE_TALL + (t << 1), text_colour & 7);
                cell(text_row + 1, col, TILE_TALL + 1 + (t << 1), text_colour & 7);
            } else
                cell(text_row, col, TILE_SMALL + t, text_colour & 7);
        }
        ++col;
    } while (c < 0x80 || c == '[');
    text_col = col;
}

/* Letters of 16x16 pixels. They use the tiles of the panel, which is not there with them. */
static uint16_t big_next;

void text_big(uint16_t a)
{
    uint8_t c, y, b, w, *t;
    uint8_t col = text_col;
    uint16_t from;

    if (!a) {
        big_next = 0;
        return;
    }
    do {
        c = orig_byte(a++);
        from = LETTERS + ((uint16_t)((c & 0x7F) - ' ') << 3);
        t = tile_at(big_next);
        for (y = 0; y != 8; ++y) {
            b = orig_byte(from++);
            w = (b & 0x80 ? 0xC0 : 0) | (b & 0x40 ? 0x30 : 0) | (b & 0x20 ? 0x0C : 0) | (b & 0x10 ? 0x03 : 0);
            pixels(t, w, y + 1);
            pixels(t + 4, w, y + 1);
            w = (b & 0x08 ? 0xC0 : 0) | (b & 0x04 ? 0x30 : 0) | (b & 0x02 ? 0x0C : 0) | (b & 0x01 ? 0x03 : 0);
            pixels(t + 64, w, y + 1);
            pixels(t + 68, w, y + 1);
            t += 8;
        }
        for (y = 0; y != 4; ++y)
            cell(text_row + (y & 1), col + (y >> 1), big_next + y, 7);
        big_next += 4;
        col += 2;
    } while (c < 0x80);
}
