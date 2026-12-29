#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/tune.h"

volatile uint16_t ticks;
volatile uint8_t frames;
uint8_t frame_ticks;
orig_read_t request;

/* --- the interrupt ---------------------------------------------------------*/

static uint8_t vectors[63];         /* 32 of them, on a multiple of 32 */
static uint8_t tune_ticks;
static volatile uint8_t by_frame;   /* 1: the interrupt plays */

static void ay_write(void)
{
    uint8_t n, last = 11;

    if (ay_shape) {
        ay_shape = 0;
        last = 14;
    }
    z80_outp(0xFFFD, 0xFF);         /* the first of the three chips, both sides */
    for (n = 0; n != last; ++n) {
        z80_outp(0xFFFD, n);
        z80_outp(0xBFFD, ay[n]);
    }
}

static void sound_step(void)
{
    uint8_t old = ZXN_READ_MMU0();

    ZXN_WRITE_MMU0(PAGE_SOUND);
    tune_step();
    ZXN_WRITE_MMU0(old);
    ay_write();
}

static void frame(void)
{
    ++frames;
    ticks += frame_ticks;
    if (!by_frame)
        return;
    tune_ticks += frame_ticks;
    if (tune_ticks < TICKS_50)
        return;
    tune_ticks -= TICKS_50;
    sound_step();
}

void machine_on(void)
{
    frame_ticks = 6;
    tune_reset();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
    if (sp_video_is_60hz())
        frame_ticks = 5;
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

uint16_t ticks_now(void)
{
    uint16_t t;

    do
        t = ticks;
    while (t != ticks);
    return t;
}

void wait_50(uint8_t n)
{
    uint16_t t = ticks_now() + (uint16_t)n * TICKS_50;

    while ((int16_t)(ticks_now() - t) < 0)
        ;
}

/* --- sound -----------------------------------------------------------------*/

static void data_with(void (*f)(uint8_t), uint8_t n)
{
    uint8_t old = ZXN_READ_MMU0();

    ZXN_WRITE_MMU0(PAGE_SOUND);
    f(n);
    ZXN_WRITE_MMU0(old);
}

void music(uint8_t n)
{
    intrinsic_di();
    tune_reset();
    data_with(tune_start, n);
    by_frame = 1;
    intrinsic_ei();
}

void music_off(void)
{
    intrinsic_di();
    by_frame = 0;
    tune_reset();
    ay_write();
    intrinsic_ei();
}

uint8_t music_plays(void)
{
    return tune_on;
}

void sound_pass(void)
{
    uint8_t n;

    for (n = 0; n != n_sounds; ++n)
        data_with(effect_start, sounds[n]);
    sound_step();
}

/* --- controls --------------------------------------------------------------*/

key_t keys_of[CONTROLS];
sp_mouse_t mouse;
uint8_t skip_key;

uint8_t key_down(uint8_t row, uint8_t bits)
{
    return !(z80_inp((uint16_t)row << 8 | 0xFE) & bits);
}

uint8_t controls(void)
{
    uint8_t r = 0, n;
    key_t *k = keys_of + CONTROLS;

    if (mouse_on) {
        sp_mouse_update(&mouse, 184, 160);
        mouse_x = (uint8_t)mouse.x;
        mouse_y = (uint8_t)mouse.y;
        return (mouse.held & SP_MOUSE_LEFT ? C_FIRE : 0) | (mouse.held & (SP_MOUSE_RIGHT | SP_MOUSE_MIDDLE) ? C_GRENADE : 0);
    }
    for (n = CONTROLS; n; --n) {
        --k;
        r <<= 1;
        if (k->row ? key_down(k->row, k->bits) : z80_inp(0x1F) & k->bits)
            r |= 1;
    }
    return r;
}

uint8_t key_any(void)
{
    return (z80_inp(0x00FE) & 0x1F) != 0x1F || (mouse_on && (z80_inp(0xFADF) & 7) != 7);
}

void keys_up(void)
{
    uint8_t n = 0;

    while (n != 3) {
        frame_wait();
        n = key_any() ? 0 : n + 1;
    }
}

void key_wait(void)
{
    keys_up();
    while (!key_any())
        ;
}

/* --- the original ----------------------------------------------------------*/

uint8_t orig_byte(uint16_t a)
{
    if (a >= LEV_FIRST)
        return lev[a - LEV_FIRST];
    a -= 0x4000;
    ZXN_WRITE_MMU0(PAGE_ORIG + (uint8_t)(a >> 13));
    return *(const uint8_t *)(a & 0x1FFF);
}
