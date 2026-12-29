/* The door of the bank, the ground, and the palettes.
 *
 * The ground scrolls as a whole. Layer 2 has 16 columns of 16 pixels, and a column of the map is
 * always in column (map & 15) of it. The scroll register does the rest. A column that comes in is
 * drawn outside of the play area, which is 184 pixels wide. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "layer2/layer2.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"

/* WORKAROUND(z88dk bank-array-integer-range): the pointers are there because z80asm warns "integer
 * range" for an index into an array of a 16K bank. The plain form has none. */
static const uint8_t rows_body[60] = ROWS;
static const uint8_t *const rows_of = rows_body;
static uint8_t column_in_body[16];
static uint8_t *const column_in = column_in_body;       /* the column of the map in each */
static uint8_t known;                                   /* they are right */
static uint16_t camera_was, camera_now;
static uint8_t last_frame;

/* --- palettes --------------------------------------------------------------*/

/* n colours from `from` in the page of the tables, darker by level / 7. */
static void colours(uint8_t select, uint16_t from, uint16_t n, uint8_t level)
{
    const uint8_t *p = (const uint8_t *)from;
    uint8_t a, b, r, g, k;

    ZXN_WRITE_MMU0(PAGE_TABLES);
    ZXN_WRITE_REG(0x43, select);
    ZXN_NEXTREG(0x40, 0);
    for (; n; --n) {
        a = *p++;
        k = *p++;
        if (level != 7) {
            r = (uint8_t)((a >> 5) * level) / 7;
            g = (uint8_t)((a >> 2 & 7) * level) / 7;
            b = (uint8_t)(((a & 3) << 1 | k) * level) / 7;
            a = r << 5 | g << 2 | b >> 1;
            k = b & 1;
        }
        ZXN_WRITE_REG(0x44, a);
        ZXN_WRITE_REG(0x44, k);
    }
    ZXN_WRITE_REG(0x43, 0x00);
}

static uint16_t ground_colours;

static void fade(uint8_t level)
{
    colours(0x10, ground_colours, 256, level);
    colours(0x20, AT_SPRITE_COLOURS, 176, level);
}

/* --- the ground ------------------------------------------------------------*/

static const uint8_t *tile_from;
static uint8_t *tile_to;

/* 16x16 pixels from tile_from to tile_to, where a row has 256. */
static void tile_draw(void) __naked __preserves_regs(iyl,iyh)
{
/* for (y = 0; y != 16; ++y, tile_from += 16, tile_to += 256)
 *     memcpy(tile_to, tile_from, 16); */
__asm
    ld hl,(_tile_from)
    ld de,(_tile_to)
    ld a,16
tile_draw_1:
    ld bc,16
    push de
    ldir
    pop de
    inc d
    dec a
    jr nz,tile_draw_1
    ret
__endasm;
}

/* The map of this stage is at 0xDA00 in its bank: 256 columns in each row. */
static void column_draw(uint8_t col)
{
    uint8_t r, t, page = PAGE_STAGES + (game.stage << 1);
    uint16_t at;
    const uint8_t *rows = rows_of + game.stage * 10;

    for (r = 0; r != 10; ++r) {
        t = rows[r];
        if (t & 0x80)
            t &= 0x7F;
        else {
            at = 0x1A00 + ((uint16_t)t << 8) + col;     /* the seventh row is in the next page */
            ZXN_WRITE_MMU0(page + (uint8_t)(at >> 13));
            t = *(const uint8_t *)(at & 0x1FFF);
        }
        ZXN_WRITE_MMU0(PAGE_GROUND + (game.stage << 1) + (t >> 5));
        ZXN_WRITE_MMU1(PAGE_L2 + (r >> 1));
        tile_from = (const uint8_t *)((uint16_t)(t & 31) << 8);
        tile_to = (uint8_t *)(0x2000 + ((uint16_t)(r & 1) << 12) + ((col & 15) << 4));
        tile_draw();
    }
    column_in[col & 15] = col;
}

/* All columns that the play area shows. */
static void columns(uint16_t left)
{
    uint8_t col = (uint8_t)(left >> 4), n;

    for (n = 12 + ((left & 15) > 8); n; --n, ++col)
        if (!known || column_in[col & 15] != col)
            column_draw(col);
}

/* Where the left edge is, for the state of the rules. The map goes one way or the other. */
static uint16_t camera_at(void)
{
    uint16_t c = (uint16_t)game.map << 4;

    if (lev[*(uint16_t *)&lev_end[0x3D] + 6 - LEV_FIRST] == 0x35)
        return (c + 8 - (game.phase << 1)) & 0x0FFF;
    return (c + (game.phase << 1)) & 0x0FFF;
}

static void scroll(uint16_t x)
{
    ZXN_WRITE_REG(0x16, (uint8_t)x);
    ZXN_WRITE_REG(0x71, 0);
}

static void layer2_on(uint8_t high)
{
    sp_l2_256_clip_set(0, LAST_X, 0, high - 1);
    ZXN_NEXTREG(0x69, 0x80);
}

static void stage_on(void)
{
    uint8_t n;

    camera = camera_was = camera_now = camera_at();
    known = 0;
    for (n = 0; n != 13; ++n)
        column_draw((uint8_t)((camera >> 4) + n));
    for (; n != 16; ++n)
        column_in[((uint8_t)(camera >> 4) + n) & 15] = (uint8_t)((camera >> 4) + n + 16);
    known = 1;
    scroll(camera);
    ground_colours = (uint16_t)game.stage << 9;
    fade(7);
    people_stage();
    layer2_on(PLAY_HIGH);
}

static void frame(uint8_t t)
{
    uint8_t part = t >= TICKS_PASS ? 64 : (uint8_t)(((uint16_t)t * 228) >> 6);
    int8_t d = (int8_t)((uint8_t)camera_now - (uint8_t)camera_was);

    camera = (camera_was + (int8_t)(((int8_t)d * (int16_t)part) >> 6)) & 0x0FFF;
    columns(camera);
    people_frame(part);
    if (frames != last_frame)
        ++late_pictures;
    frame_wait();
    last_frame = frames;
    ++pictures;
    scroll(camera);
    people_send();
}

/* --- the title -------------------------------------------------------------*/

#define TITLE_FROM 0x8BCE           /* 64 rows of 10 bytes, 80 of colours, for each picture */

static void title(uint8_t n)
{
    uint8_t x, y, b = 0, line, *to, page;
    uint16_t a = TITLE_FROM + (uint16_t)n * 720, m = (uint16_t)n * 5120;
    const uint8_t *from;

    ZXN_NEXTREG(0x69, 0x00);
    sp_l2_256_clear(0);
    scroll(0);
    ground_colours = AT_TITLE_COLOURS;
    fade(7);
    for (y = 0; y != 64; ++y) {
        line = n & 1 ? y : y + 72;     /* low, high, low, high */
        ZXN_WRITE_MMU1(PAGE_L2 + (line >> 5));
        to = (uint8_t *)(0x2000 + ((uint16_t)(line & 31) << 8) + (n == 1 || n == 2 ? 96 : 0));
        for (x = 0; x != 80; ++x) {
            if (!(x & 7))
                b = orig_byte(a++);
            page = PAGE_TITLE + (uint8_t)(m >> 13);
            ZXN_WRITE_MMU0(page);
            from = (const uint8_t *)(m & 0x1FFF);
            *to++ = b & 0x80 ? ~*from : *from;
            b <<= 1;
            ++m;
        }
    }
    sp_l2_256_clip_set(0, LAST_X, 0, 191);
    ZXN_NEXTREG(0x69, 0x80);
}

/* --- the end of the player -------------------------------------------------*/

static uint8_t *row_at;
static uint8_t row_keep;
static uint16_t dice;

/* A row of the play area, which wraps at the end of the 256: a random number of 0 to 127 for each point. One that is not below
 * row_keep, and is odd, makes the point black. The speaker takes a bit of the last one. */
static void row_crumble(void) __naked __preserves_regs(iyl,iyh)
{
/* for (n = 184; n; --n, ++row_at) {
 *     dice = dice & 1 ? dice >> 1 ^ 0xB400 : dice >> 1;
 *     r = dice & 127;
 *     if (r >= row_keep && r & 1)
 *         *row_at = 0;
 * }
 * z80_outp(0xFE, r & 0x18); */
__asm
    ld hl,(_row_at)
    ld de,(_dice)
    ld a,(_row_keep)
    ld c,a
    ld b,184
row_crumble_1:
    srl d
    rr e
    jr nc,row_crumble_2
    ld a,d
    xor 0xB4
    ld d,a
row_crumble_2:
    ld a,e
    and 127
    cp c
    jr c,row_crumble_3
    rrca
    jr nc,row_crumble_3
    ld (hl),0
row_crumble_3:
    inc l
    djnz row_crumble_1
    ld (_dice),de
    ld a,e
    and 0x18
    out (0xFE),a
    ret
__endasm;
}

/* n goes from 7 to 1, 6 frames each. The original keeps fewer points each time, with a noise. */
static void crumble(uint8_t n)
{
    uint8_t y;
    uint16_t end = ticks_now() + 6 * TICKS_50;

    dice |= 1;
    row_keep = n << 3;
    colours(0x20, AT_SPRITE_COLOURS, 176, n - 1);
    for (y = 0; y != PLAY_HIGH; ++y) {
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        row_at = (uint8_t *)(0x2000 + ((uint16_t)(y & 31) << 8) + (uint8_t)camera);
        row_crumble();
    }
    row_keep = 128;                     /* only the noise, over black */
    ZXN_WRITE_MMU1(PAGE_L2 + 5);
    row_at = (uint8_t *)0x3F00;
    while ((int16_t)(ticks_now() - end) < 0)
        row_crumble();
    z80_outp(0xFE, 0);
}

/* --- the door --------------------------------------------------------------*/

void *view_run(void *request)
{
    way_t *w = request;
    uint16_t n = w->n;

    switch (w->what) {
    case VIEW_ON:
        letters_make();
        ZXN_NEXTREG(0x4A, 0x00);    /* behind everything: black */
        ZXN_NEXTREG(0x4C, 0x0F);    /* no tile has a pixel of 15 */
        ZXN_NEXTREG(0x6E, 0x00);    /* the map at 0x4000 */
        ZXN_NEXTREG(0x6F, 0x0A);    /* the tiles at 0x4A00 */
        ZXN_NEXTREG(0x68, 0x80);    /* no ULA */
        box.row = box.col = 0;
        box.wide = 32;
        box.high = ROWS_ALL;
        for (n = 0; n != 1280; ++n) {
            ((uint8_t *)0x4000)[n << 1] = TILE_SMALL;
            ((uint8_t *)0x4001)[n << 1] = 0;
        }
        ZXN_NEXTREG(0x6B, 0x82);    /* 40 columns, 512 tiles, above the ULA */
        people_on();
        break;
    case VIEW_STAGE:
        stage_on();
        break;
    case VIEW_PASS:
        ++passes;
        camera_was = camera_now;
        camera_now = camera_at();
        people_pass();
        break;
    case VIEW_FRAME:
        frame((uint8_t)n);
        break;
    case VIEW_FADE:
        fade((uint8_t)n);
        break;
    case VIEW_OFF:
        ZXN_NEXTREG(0x69, 0x00);
        people_clear();
        break;
    case VIEW_TITLE:
        title((uint8_t)n);
        break;
    case VIEW_PANEL:
        panel_make();
        panel_draw();
        break;
    case VIEW_COUNTS:
        panel_counts();
        break;
    case VIEW_TEXT:
        text_print(n);
        break;
    case VIEW_PAINT:
        box_paint((uint8_t)n);
        break;
    case VIEW_CLEAR:
        box_clear();
        break;
    case VIEW_BIG:
        text_big(n);
        break;
    case VIEW_CRUMBLE:
        crumble((uint8_t)n);
        break;
    case VIEW_ICONS:
        panel_stage();
        break;
    }
    return 0;
}
