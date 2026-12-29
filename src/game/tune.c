/* The player of the tunes and effects. The formats are in docs/map.md, "Sound".
 *
 * A tune has three voices. A voice has a list of patterns, and a pattern is notes and
 * commands. An effect uses the first and the third voice, over the tune. */
#include <stdint.h>

#include "game/tune.h"

#define SHAPES   0xAEB5             /* loudness by time: a word for each. The byte before one is its speed */
#define CHORDS   0xAE74
#define PITCHES  0xADB4
#define TUNES    0xAF79
#define EFFECTS  0xB092

#define F_HALF   0x01               /* changes at each step */
#define F_MIX    0x02
#define F_SLIDE  0x04
#define F_WALK   0x08               /* the note goes up or down at each row */
#define F_SHAPE  0x20
#define F_UP     0x80

#define V_ON     0x40               /* vibrato */
#define V_HALF   0x80
#define V_GROWS  0x20

typedef struct {
    uint8_t flags;
    uint16_t at, list;              /* the pattern, and the list of patterns */
    uint8_t next;
    int16_t slid;
    uint16_t chord, chord_first;
    int8_t slide;
    uint8_t slide_wait, speed, wait, length, note, loud;
    uint16_t shape, shape_at;
    uint8_t shape_loud, shape_wait;
    uint8_t v_depth, v_step, v_now, vibrato;
    uint8_t is_noise, drum, bits;
} voice_t;

uint8_t ay[14], ay_shape;
volatile uint8_t tune_on;

static voice_t voices[3];
static uint8_t tempo, rows, transpose, mixer, noise, noise_now;

/* The record of an effect, and what of it moves. */
static struct {
    uint8_t length, period;
    uint16_t tone1, tone3;
    uint8_t env, mix;
    uint16_t add1, add3;
    uint8_t way1, way3, repeats, random, shape;
} fx;
static uint8_t fx_on, fx_count, fx_noise;
static uint16_t fx_1, fx_3, chance = 0xACE1;

static uint16_t word(uint16_t a)
{
    return SND(a) | (uint16_t)SND(a + 1) << 8;
}

static void quiet(void)
{
    uint8_t n;

    for (n = 0; n != 14; ++n)
        ay[n] = 0;
    ay[7] = 0x3F;
    ay_shape = 1;
}

void tune_reset(void)
{
    tune_on = fx_on = 0;
    quiet();
}

void tune_start(uint8_t n)
{
    voice_t *v = voices;
    uint8_t k, *p;
    uint16_t t = TUNES + n;

    tempo = SND(t);
    ++t;
    for (k = 0; k != 3; ++k, ++v, t += 2) {
        p = (uint8_t *)v;
        do
            *p++ = 0;
        while (p != (uint8_t *)(v + 1));
        v->list = word(t);
        v->at = word(v->list);
        v->next = 2;
        v->wait = 1;
        v->bits = 9 << k;
    }
    transpose = 0;
    rows = 1;
    tune_on = 1;
}

/* --- a voice ---------------------------------------------------------------*/

static void mix_set(voice_t *v, uint8_t m)
{
    mixer = (mixer & ~v->bits) | (m & v->bits);
}

/* The next row: commands up to a note or a rest. */
static void row(voice_t *v)
{
    uint8_t c;
    uint16_t t;

    if (--v->wait) {
        if (v->flags & F_WALK) {
            if (v->flags & F_UP)
                ++v->note;
            else
                --v->note;
        }
        return;
    }
    v->flags = 0;
    for (;;) {
        c = SND(v->at++);
        if (c < 0x80) {
            v->note = c;
            if (v->is_noise)
                noise = c;
            v->shape_at = v->shape;
            v->shape_loud = v->loud = SND(v->shape);
            v->shape_wait = v->speed;
            v->flags |= F_SHAPE;
            break;
        }
        if (c >= 0xE0)
            v->length = c - 0xDF;
        else if (c >= 0xD0) {
            t = SHAPES + ((c - 0xD0) << 1);
            v->shape = word(t);
            v->speed = SND(v->shape - 1);
        } else if (c >= 0xC0) {
            t = CHORDS + (c - 0xC0);
            v->chord = v->chord_first = t + SND(t);
        } else if (c >= 0xB8)
            tempo = c - 0xB7;
        else if (c == 0x80) {
            v->loud = 0;
            break;
        } else if (c == 0x8F)
            break;
        else switch (c) {
        case 0x81:
            v->vibrato = 0;
            break;
        case 0x82:
            v->vibrato = V_ON;
            break;
        case 0x83:
            v->vibrato = V_ON | V_HALF;
            break;
        case 0x84:
            v->slid = 0;
            v->slide = (int8_t)SND(v->at++);
            v->slide_wait = SND(v->at++);
            v->flags |= F_SLIDE;
            break;
        case 0x85:
            v->flags |= F_WALK;
            break;
        case 0x86:
            v->flags |= F_WALK | F_UP;
            break;
        case 0x87:
            t = word(v->list + v->next);
            v->next += 2;
            if (!t) {
                t = word(v->list);
                v->next = 2;
            }
            v->at = t;
            break;
        case 0x88:
            v->v_step = SND(v->at++);
            v->v_depth = v->v_now = SND(v->at++);
            break;
        case 0x89:
            transpose = SND(v->at++);
            break;
        case 0x8A:
            mix_set(v, 0x38);
            v->is_noise = 0;
            break;
        case 0x8B:
            mix_set(v, 0x07);
            v->is_noise = 1;
            break;
        case 0x8C:
            mix_set(v, 0);
            v->is_noise = 1;
            break;
        case 0x8D:
            v->flags |= F_MIX;
            break;
        case 0x8E:
            tune_on = 0;
            return;
        case 0x90:
            v->drum = 0xFF;
            break;
        case 0x91:
            v->drum = 0;
            break;
        }
    }
    if (c == 0x80 || c == 0x8F)
        v->flags &= ~F_SHAPE;
    v->wait = v->length;
    if (v->drum && !fx_on)
        v->drum = 0xFF;
}

/* A step of the note: writes its pitch and loudness for voice k. */
static void sing(voice_t *v, uint8_t k)
{
    uint8_t c = v->flags, a, n, b, m;
    int16_t d;
    uint16_t pitch;

    if (c & F_SHAPE) {
        if (v->shape_wait)
            --v->shape_wait;
        else {
            v->shape_wait = v->speed;
            a = SND(v->shape_at + 1);
            if (!(a & 0x80)) {
                ++v->shape_at;
                v->shape_loud = a;
            }
        }
        v->loud = v->shape_loud;
    }
    a = SND(v->chord++);
    if (a & 0x80) {
        v->chord = v->chord_first;
        a &= 0x7F;
    }
    n = a + transpose + v->note;
    pitch = word(PITCHES + (uint8_t)(n << 1));
    if (v->vibrato & V_ON) {
        b = v->v_depth << 1;
        a = v->v_now;
        if (!(v->vibrato & V_HALF) || !(c & F_HALF)) {
            if (v->vibrato & V_GROWS) {
                a += v->v_step;
                if (a >= b) {
                    v->vibrato &= ~V_GROWS;
                    a = b;
                }
            } else if (a >= v->v_step)
                a -= v->v_step;
            else {
                v->vibrato |= V_GROWS;
                a = 0;
            }
            v->v_now = a;
        }
        d = (int16_t)a - (b >> 1);
        a = n << 1;
        if (a < 0x60)
            do {
                d <<= 1;
                a += 0x18;
            } while (a < 0x60);
        pitch += d;
    }
    v->flags = c ^ F_HALF;
    if (c & F_SLIDE) {
        if (!--v->slide_wait) {
            v->slide_wait = 1;
            v->slid += v->slide;
            pitch += v->slid;
        }
    }
    m = mixer;
    if ((c & (F_HALF | F_MIX)) == (F_HALF | F_MIX)) {
        noise_now = noise ^ 8;
        m = 7;
    }
    ay[7] = (ay[7] & ~v->bits) | (m & v->bits);
    if (v->drum & 0x80) {
        v->drum = 0x7F;
        ay[7] &= ~(v->bits & 0x38);
        noise_now = 0x41;
    }
    ay[k << 1] = (uint8_t)pitch;
    ay[(k << 1) + 1] = (uint8_t)(pitch >> 8);
    ay[8 + k] = v->loud;
}

/* --- the effects -----------------------------------------------------------*/

void effect_start(uint8_t n)
{
    uint16_t a = word(EFFECTS + (n << 1));
    uint8_t *p = (uint8_t *)&fx, k;

    for (k = 17; k; --k)
        *p++ = SND(a++);
    fx_count = fx.period;
    fx_1 = fx.tone1;
    fx_3 = fx.tone3;
    fx_noise = (uint8_t)fx_1;
    ay[12] = fx.env;
    ay[13] = fx.shape;
    ay_shape = 1;
    fx_on = 1;
}

static uint8_t dice(void)
{
    uint8_t n = 8;

    do
        chance = chance & 1 ? chance >> 1 ^ 0xB400 : chance >> 1;
    while (--n);
    return (uint8_t)chance;
}

static uint16_t slide(uint16_t t, uint8_t way, uint16_t by)
{
    if (!way)
        return t;
    return way & 0x80 ? t + by : t - by;
}

static void effect_step(void)
{
    uint8_t r;

    if (!fx.length) {
        fx_on = 0;
        quiet();
        return;
    }
    --fx.length;
    if (!fx_count) {
        if (!fx.repeats)
            return;
        --fx.repeats;
        fx_count = fx.period;
        r = fx.random ? dice() : 0;
        fx_1 = (uint8_t)((uint8_t)fx.tone1 + r) | (uint16_t)(((fx.tone1 >> 8) + r) & 15) << 8;
        fx_3 = fx.tone3;
    }
    --fx_count;
    fx_1 = slide(fx_1, fx.way1, fx.add1);
    fx_3 = slide(fx_3, fx.way3, fx.add3);
    fx_noise = (uint8_t)fx_1;
}

/* --- a step ----------------------------------------------------------------*/

void tune_step(void)
{
    uint8_t k;

    if (fx_on)
        effect_step();
    if (tune_on) {
        noise_now = noise;
        if (!--rows) {
            for (k = 0; k != 3; ++k) {
                row(&voices[k]);
                if (!tune_on) {
                    quiet();
                    return;
                }
            }
            rows = tempo;
        }
        for (k = 0; k != 3; ++k)
            sing(&voices[k], k);
        ay[6] = noise_now;
    }
    if (fx_on) {
        ay[0] = (uint8_t)fx_1;
        ay[1] = (uint8_t)(fx_1 >> 8);
        ay[4] = (uint8_t)fx_3;
        ay[5] = (uint8_t)(fx_3 >> 8);
        ay[6] = fx_noise;
        ay[7] = (ay[7] | 0x2D) & fx.mix;
        ay[8] = ay[10] = 0x10;
    }
}
