/* All things on hardware sprites, and the sight. A picture is a block of 4-bit tiles that the
 * loader made. Pattern RAM is a cache of the tiles: a tile keeps its slot until another needs it.
 *
 * The rules move a thing once in a pass. Between two passes it goes from its old place to the new
 * one, a step in each frame. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "sprite/sprite.h"
#include "view/view.h"
#include "view/inside.h"

#define SLOTS     125               /* of 128. The rest are the sight */
#define NONE      0xFF
#define MAX_SEND  80
#define N_FRAMES  102
#define SIGHTS    0xBB4E            /* 3 pictures of 16x16: as it is, and two for a hit */
#define P_SIGHT   9                 /* and 10 */

typedef struct {
    uint8_t there;
    int16_t x, y;                   /* pixels of the play area */
} spot_t;

/* A sprite of this stage. */
typedef struct {
    uint16_t first;                 /* its first tile */
    uint8_t across, down;           /* 0 across: there is none */
    uint8_t palette, right;         /* and how far right it is */
} look_t;

/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static look_t looks_body[N_FRAMES];
static look_t *const looks = looks_body;
static spot_t was_body[N_OBJ], now_body[N_OBJ];
static spot_t *const was = was_body, *const now = now_body;
static uint8_t slot_of_body[N_TILES];
static uint8_t *const slot_of = slot_of_body;
static uint16_t tile_in_body[SLOTS];
static uint16_t *const tile_in = tile_in_body;
static uint8_t used_body[SLOTS];
static uint8_t *const used = used_body;         /* the picture that showed it last */
static uint8_t picture, next_slot, n_send, n_last;
static int16_t sight_wx, sight_wy, sight_x, sight_y;

static uint8_t sprites_body[128 * 5];
static uint8_t *const sprites = sprites_body;
static uint8_t *put;
static uint8_t send_slot_body[MAX_SEND];
static uint8_t *const send_slot = send_slot_body;
static uint16_t send_tile_body[MAX_SEND];
static uint16_t *const send_tile = send_tile_body;

/* --- to the hardware -------------------------------------------------------*/

static const uint8_t *send_from;
static uint8_t send_n;

/* 128 bytes from send_from to the pattern that port 0x303B selected, by DMA. */
static void tile_out(void) __naked __preserves_regs(d,e,iyl,iyh)
{
/* for (n = 0; n != 128; ++n)
 *     z80_outp(0x5B, send_from[n]); */
__asm
    ld hl,(_send_from)
    ld (tile_out_a),hl
    ld hl,tile_out_list
    ld bc,0x106B
    otir
    ret
tile_out_list:
    defb 0x83                       ; stop
    defb 0x7D                       ; A to B, with address and length
tile_out_a:
    defw 0
    defw 128
    defb 0x54, 0x02                 ; A: memory, up, 2 cycles
    defb 0x68, 0x02                 ; B: port, fixed, 2 cycles
    defb 0xAD                       ; all at once, to
    defw 0x005B
    defb 0x82                       ; stop at the end
    defb 0xCF                       ; load
    defb 0x87                       ; go
__endasm;
}

/* send_n sprites of 5 bytes from `sprites`, from sprite 0 on. */
static void sprites_out(void) __naked __preserves_regs(iyl,iyh)
{
/* z80_outp(0x303B, 0);
 * for (n = send_n * 5; n; --n)
 *     z80_outp(0x57, *send_from++); */
__asm
    ld bc,0x303B
    xor a
    out (c),a
    ld a,(_send_n)
    or a
    ret z
    ld hl,(_send_from)
    ld c,0x57
sprites_out_1:
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jr nz,sprites_out_1
    ret
__endasm;
}

static void pattern_at(uint8_t slot)
{
    z80_outp(0x303B, slot >> 1 | (slot & 1) << 7);
}

/* --- the start -------------------------------------------------------------*/

static void sight_make(void)
{
    uint8_t n, y, i, b, k, d, c, *t;
    uint16_t a = SIGHTS;
    static uint8_t own[128];

    for (n = 0; n != 3; ++n) {
        for (y = 0; y != 16; ++y)
            for (i = 0; i != 2; ++i) {
                t = own + (y << 3) + ((i ^ (y & 1)) << 2);
                k = orig_byte(a++);
                d = orig_byte(a++);
                for (b = 4; b; --b) {
                    c = d & 0x80 ? 0x20 : k & 0x80 ? 0 : 0x10;
                    c |= d & 0x40 ? 0x02 : k & 0x40 ? 0 : 0x01;
                    *t++ = c;
                    d <<= 2;
                    k <<= 2;
                }
            }
        pattern_at(SLOTS + n);
        send_from = own;
        tile_out();
    }
}

void people_on(void)
{
    ZXN_NEXTREG(0x15, 0x41);        /* sprites on, number 0 on top, over Layer 2, over the tilemap */
    ZXN_NEXTREG(0x4B, 0x00);        /* 0 is transparent */
    sp_spr_clip_set(0, LAST_X, 0, LAST_Y);
    sight_make();
    people_clear();
}

void people_clear(void)
{
    uint8_t *p = sprites, n;

    for (n = 128; n; --n) {
        p[0] = p[1] = p[2] = p[4] = 0;
        p[3] = 0x40;
        p += 5;
    }
    send_from = sprites;
    send_n = 128;
    sprites_out();
    n_last = 0;
}

typedef struct {
    uint8_t bank, wide, high, palette;
    uint16_t at, first;
} picture_t;

void people_stage(void)
{
    uint8_t n;
    uint16_t t;
    const uint8_t *w;
    const picture_t *p;
    look_t *k = looks;

    ZXN_WRITE_MMU0(PAGE_TABLES);
    w = (const uint8_t *)AT_WHICH + (uint16_t)game.stage * (N_FRAMES * 2);
    for (n = N_FRAMES; n; --n, ++k, w += 2) {
        k->across = 0;
        if (*w == NONE)
            continue;
        p = (const picture_t *)AT_PICTURES + *w;
        k->first = p->first;
        k->across = (p->wide + 1) >> 1;
        k->down = (p->high + 15) >> 4;
        k->palette = p->palette << 4;
        k->right = w[1];
    }
    for (t = 0; t != N_TILES; ++t)
        slot_of[t] = NONE;
    for (n = 0; n != SLOTS; ++n) {
        tile_in[n] = 0xFFFF;
        used[n] = 0;
    }
    for (n = 0; n != N_OBJ; ++n)
        now[n].there = 0;
    picture = 1;
    next_slot = 0;
    people_clear();
    people_pass();
    sight_wx = sight_x;
    sight_wy = sight_y;
}

/* --- a pass ----------------------------------------------------------------*/

void people_pass(void)
{
    uint8_t n;
    const obj_t *o = objs;
    spot_t *s = now, *w = was;
    int16_t d;

    for (n = N_OBJ; n; --n, ++o, ++s, ++w) {
        *w = *s;
        s->there = o->frame != GONE && o->x < 0x80;
        if (!s->there)
            continue;
        s->x = ((int16_t)o->x << 1) - 48;
        s->y = (int16_t)o->y - 32;
        d = s->x - w->x;
        if (!w->there || d > 40 || d < -40)
            *w = *s;
        d = s->y - w->y;
        if (d > 40 || d < -40)
            *w = *s;
    }
    sight_wx = sight_x;
    sight_wy = sight_y;
    sight_x = ((int16_t)game.sight_x - 6) << 3;
    sight_y = ((int16_t)game.sight_y - 4) << 3;
}

/* --- a frame ---------------------------------------------------------------*/

static uint8_t slot_for(uint16_t tile)
{
    uint8_t s = slot_of[tile], n;

    if (s != NONE) {
        used[s] = picture;
        return s;
    }
    if (n_send == MAX_SEND)
        return NONE;
    s = next_slot;
    for (n = SLOTS; used[s] == picture; --n) {
        if (!n)
            return NONE;
        if (++s == SLOTS)
            s = 0;
    }
    if (tile_in[s] != 0xFFFF)
        slot_of[tile_in[s]] = NONE;
    tile_in[s] = tile;
    slot_of[tile] = s;
    used[s] = picture;
    next_slot = s + 1 == SLOTS ? 0 : s + 1;
    send_slot[n_send] = s;
    send_tile[n_send] = tile;
    ++n_send;
    return s;
}

static void sprite(int16_t x, int16_t y, uint8_t palette, uint8_t slot)
{
    x += 32;
    y += 32;
    put[0] = (uint8_t)x;
    put[1] = (uint8_t)y;
    put[2] = palette | (uint8_t)((uint16_t)x >> 8);
    put[3] = 0xC0 | slot >> 1;
    put[4] = slot & 1 ? 0xC0 : 0x80;
    put += 5;
}

static uint8_t is_empty(uint16_t tile)
{
    return empty_tiles[tile >> 3] & 1 << (tile & 7);
}

static void draw(const look_t *k, int16_t x, int16_t y)
{
    uint16_t t = k->first;
    uint8_t r, c, s;
    int16_t at;

    for (r = k->down; r; --r, y += 16)
        for (c = k->across, at = x; c; --c, ++t, at += 16) {
            if (at <= -16 || at >= PLAY_WIDE || y <= -16 || y >= PLAY_HIGH || is_empty(t))
                continue;
            if (put == sprites + sizeof sprites_body) {
                ++slots_short;
                return;
            }
            s = slot_for(t);
            if (s == NONE) {
                ++slots_short;
                continue;
            }
            sprite(at, y, k->palette, s);
        }
}

/* From the old place to the new one, in 64ths. They are near. */
static int16_t between(int16_t a, int16_t b, uint8_t f)
{
    int8_t d = (int8_t)(b - a);

    if (d < 0)
        return a - (int16_t)(((uint16_t)(uint8_t)-d * f) >> 6);
    return a + (int16_t)(((uint16_t)(uint8_t)d * f) >> 6);
}

void people_frame(uint8_t part)
{
    uint8_t n, plane, f, seen;
    const obj_t *o;
    const look_t *k;
    int16_t x, y;

    if (!++picture)
        picture = 1;
    put = sprites;
    n_send = 0;

    if (mouse_on) {
        x = (int16_t)mouse_x - 8;
        y = (int16_t)mouse_y - 8;
    } else {
        x = between(sight_wx, sight_x, part);
        y = between(sight_wy, sight_y, part);
    }
    f = game.sight_hit;
    f = f == 1 ? 0 : f & 1 ? 1 : 2;
    sprite(x, y, (f ? P_SIGHT + 1 : P_SIGHT) << 4, SLOTS + f);

    for (plane = 1; plane != 7; ++plane)            /* the nearest first */
        for (n = N_OBJ, o = objs + N_OBJ; n; ) {
            --n;
            --o;
            if (o->plane != plane || !now[n].there || o->frame == GONE)
                continue;
            f = (o->x & 3) + o->frame;
            if (f >= N_FRAMES)
                continue;
            k = looks + f;
            if (!k->across)
                continue;
            x = between(was[n].x, now[n].x, part) - ((o->x & 3) << 1) + k->right;
            y = between(was[n].y, now[n].y, part);
            draw(k, x, y);
        }
    seen = (uint8_t)((uint16_t)(put - sprites) / 5);
    for (n = seen; n < n_last; ++n) {
        put[0] = put[1] = put[2] = put[4] = 0;
        put[3] = 0x40;
        put += 5;
    }
    send_n = n_last > seen ? n_last : seen;
    n_last = seen;
}

void people_send(void)
{
    uint8_t n;
    uint16_t t;

    send_from = sprites;
    sprites_out();
    for (n = 0; n != n_send; ++n) {
        pattern_at(send_slot[n]);
        t = send_tile[n];
        ZXN_WRITE_MMU0(PAGE_TILES + (uint8_t)(t >> 6));
        send_from = (const uint8_t *)(((uint8_t)t & 63) << 7);
        tile_out();
    }
}
