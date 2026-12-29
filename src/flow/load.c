/* The loads. All of the original goes to RAM once, and the pictures are made there: our
 * difference, from the end of the NEX, over the original's bits. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "file/file.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"
#include "flow.h"

#define PAGE_SPARE 87

static uint8_t failed;

/* --- the disk --------------------------------------------------------------
 *
 * 9 sectors of 512 bytes in a track, after a header of 256. In the file their order is 1, 6, 2,
 * 7, 3, 8, 4, 9, 5, and in track 27 it starts at 6. */
static void track_read(uint8_t track)
{
    request.file = 0;
    request.pos = 256 + (uint32_t)track * 4864 + 256;
    request.len = 4608;
    request.page = PAGE_SPARE;
    request.off = 0;
    if (sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK))
        failed = 1;
}

/* The place of sector n, 0 to 8, in the track that was read. */
static uint16_t sector_at(uint8_t track, uint8_t n)
{
    uint8_t k = n < 5 ? n << 1 : ((n - 5) << 1) + 1;

    if (track == 27)
        k = k ? k - 1 : 8;
    return (uint16_t)k << 9;
}

/* n bytes from the start of a track on, to a page. */
static void tracks(uint8_t track, uint8_t page, uint16_t off, uint16_t n)
{
    uint8_t s;
    uint16_t k, part;
    const uint8_t *from;

    for (; n; ++track) {
        track_read(track);
        for (s = 0; s != 9 && n; ++s) {
            from = (const uint8_t *)sector_at(track, s);
            k = n < 512 ? n : 512;
            n -= k;
            while (k) {
                part = 8192 - off;
                if (part > k)
                    part = k;
                ZXN_WRITE_MMU0(PAGE_SPARE);
                ZXN_WRITE_MMU1(page);
                memcpy((uint8_t *)0x2000 + off, from, part);
                from += part;
                k -= part;
                off += part;
                if (off == 8192) {
                    off = 0;
                    ++page;
                }
            }
        }
        ZXN_WRITE_MMU0(0xFF);
        ZXN_WRITE_MMU1(0xFF);
    }
}

static void original(void)
{
    uint8_t n;

    tracks(10, PAGE_ORIG, 0x5CD8 - 0x4000, 0xC000 - 0x5CD8);
    for (n = 0; n != 6; ++n)
        tracks(16 + (n << 2), PAGE_STAGES + (n << 1), 0, 16384);
    track_read(1);                      /* the loader has 26 bytes that go to 0xE420 of bank 7 */
    ZXN_WRITE_MMU0(PAGE_SPARE);
    ZXN_WRITE_MMU1(PAGE_STAGES + 11);
    memcpy((uint8_t *)0x2000 + 0x0420, (const uint8_t *)sector_at(1, 4) + 0x191, 26);
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

/* --- our own ---------------------------------------------------------------*/

static void ours(void)
{
    uint8_t page;
    uint32_t at = 0;                    /* from there, back over all of ours */

    if (sp_nex_data_seek(at - GAME_BIN))
        failed = 1;
    for (page = PAGE_GROUND; page != PAGE_TABLES + 1; ++page) {
        ZXN_WRITE_MMU3(page);
        if (sp_nex_data_read((void *)0x6000, 8192) != 8192)
            failed = 1;
    }
    ZXN_WRITE_MMU3(11);
}

/* --- the ground ------------------------------------------------------------*/

static uint8_t *line_to;
static uint8_t line_bits;

/* The original's 8 pixels over the 8 bytes of the difference at line_to. */
static void line_over(void) __naked __preserves_regs(d,e,iyl,iyh)
{
/* for (n = 8; n; --n, line_bits <<= 1, ++line_to)
 *     if (line_bits & 0x80)
 *         *line_to = ~*line_to; */
__asm
    ld hl,(_line_to)
    ld a,(_line_bits)
    ld c,a
    ld b,8
line_over_1:
    rl c
    jr nc,line_over_2
    ld a,(hl)
    cpl
    ld (hl),a
line_over_2:
    inc hl
    djnz line_over_1
    ld (_line_to),hl
    ret
__endasm;
}

static void ground(void)
{
    uint8_t s, n, k;
    const uint8_t *p;

    for (s = 0; s != 6; ++s) {
        ZXN_WRITE_MMU0(PAGE_STAGES + (s << 1));
        p = (const uint8_t *)0;
        for (n = 0; n != N_GROUND; ++n, p += 96) {  /* a tile, and three times the same, moved */
            if (!(n & 31)) {
                ZXN_WRITE_MMU1(PAGE_GROUND + (s << 1) + (n >> 5));
                line_to = (uint8_t *)0x2000;
            }
            for (k = 32; k; --k) {
                line_bits = *p++;
                line_over();
            }
        }
    }
}

/* --- the sprites -----------------------------------------------------------*/

typedef struct {
    uint8_t bank, wide, high, palette;
    uint16_t at, first;
} picture_t;

/* Two pixels of dark and of light.
 * WORKAROUND(z88dk bank-array-integer-range): the pointer is there because z80asm warns "integer
 * range" for an index into an array of a 16K bank. The plain form has none. */
static const uint8_t dark_body[4] = { 0x00, 0x01, 0x10, 0x11 }, light_body[4] = { 0x00, 0x02, 0x20, 0x22 };
static const uint8_t *const dark = dark_body, *const light = light_body;

static void sprite(const picture_t *p)
{
    uint8_t y, i, x, k, d, n, page, across = (p->wide + 1) >> 1;
    uint16_t t, row = p->first;
    const uint8_t *from;
    uint8_t *to;

    page = p->bank == 0xFF ? PAGE_ORIG + (uint8_t)((p->at - 0x4000) >> 13) : PAGE_STAGES + (p->bank << 1) + (uint8_t)((p->at - 0xC000) >> 13);
    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    from = (const uint8_t *)(p->at & 0x1FFF);
    for (y = 0; y != p->high; ++y) {
        if (y && !(y & 15))
            row += across;
        for (i = 0; i != p->wide; ++i) {
            x = y & 1 ? p->wide - 1 - i : i;
            k = *from++;
            d = *from++;
            k = ~(k | d);               /* neither what is behind, nor light */
            t = row + (x >> 1);
            if (k | d)
                empty_tiles[t >> 3] &= ~(1 << (t & 7));
            ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(t >> 6));
            to = (uint8_t *)(0x4000 + (((uint8_t)t & 63) << 7) + ((y & 15) << 3) + ((x & 1) << 2));
            for (n = 4; n; --n) {
                *to++ ^= dark[k >> 6] | light[d >> 6];
                k <<= 2;
                d <<= 2;
            }
        }
    }
}

static void sprites(void)
{
    static picture_t one;
    uint8_t n;

    memset(empty_tiles, 0xFF, sizeof empty_tiles);
    for (n = 0; n != N_PICTURES; ++n) {
        ZXN_WRITE_MMU0(PAGE_TABLES);
        one = ((const picture_t *)AT_PICTURES)[n];
        sprite(&one);
    }
}

/* --- all -------------------------------------------------------------------*/

uint8_t load_all(void)
{
    uint8_t n;
    uint16_t a;

    failed = 0;
    if (load_palette(SET_PANEL, 0x30))
        failed = 1;
    original();
    ours();
    if (failed)
        return 0;
    ground();
    sprites();
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(11);
    for (n = 0; n != 10; ++n) {         /* the effects: their first and last bytes */
        a = 0xB092 + (n << 1);
        a = orig_byte(a) | (uint16_t)orig_byte(a + 1) << 8;
        sound_time[n] = orig_byte(a);
        sound_last[n] = orig_byte(a + 16);
    }
    return 1;
}

void load_stage(void)
{
    uint8_t page = PAGE_STAGES + (game.stage << 1), n;
    uint16_t a;

    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    memcpy(lev, (const uint8_t *)(LEV_FIRST - 0xC000), LEV_SIZE);
    memcpy(lev_end, (const uint8_t *)(END_FIRST - 0xC000), 64);
    a = *(uint16_t *)&lev_end[0x33] + ((uint16_t)ODD_FIRST << 8) - 0xC000;
    for (n = 0; n != 8; ++n, a += 256)
        memcpy(odd_scores + (n << 4), (const uint8_t *)(a & 0x3FFF), 16);
}
