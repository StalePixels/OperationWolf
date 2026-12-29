/* The rules. Names of places in the comments, such as FFF5, are those of docs/map.md. */
#include <stdint.h>

#include "rules.h"

#define LEV(a)    lev[(uint16_t)((a) - LEV_FIRST)]
#define HEAD(a)   (*(const uint16_t *)&lev_end[(a) - END_FIRST])
#define H_INIT    HEAD(0xFFEF)      /* pairs: wave, type */
#define H_RANDOM  HEAD(0xFFF1)      /* 64 types */
#define H_SCORES  HEAD(0xFFF3)
#define H_TYPES   HEAD(0xFFF5)
#define H_COUNTS  HEAD(0xFFF7)
#define H_PACE    HEAD(0xFFF9)
#define H_SPRITES HEAD(0xFFED)
#define N_INIT    lev_end[0x3F]
#define N_TYPES   61

static uint8_t rec_sound, rec_what, rec_score, rec_page;

/* The lower number wins. Leaves in aim_x and aim_y what the original has in the registers of
 * its grenade after this (see blast). */
static uint8_t aim_x, aim_y;

static void sound(uint8_t n)
{
    aim_x = 0xB6;
    aim_y = 0x9A;
    if (game.loud < n)
        return;
    game.loud = n;
    game.loud_time = sound_time[n];
    aim_x = sound_last[n];
    aim_y = 0x0D;
    if (n_sounds != sizeof sounds)
        sounds[n_sounds++] = n;
}

static uint16_t word(uint16_t a)
{
    return LEV(a) | (uint16_t)LEV(a + 1) << 8;
}

/* The address of record n, or 0. The original has a count that can be a number with no
 * record (see relief below). It then made a thing of whatever bytes it found. */
static uint16_t record(uint8_t n)
{
    return n < N_TYPES ? word(H_TYPES + ((uint16_t)n << 1)) : 0;
}

/* --- score and counts, decimal ---------------------------------------------*/

/* As the Z80's ADC and DAA: some hits have a score that is not decimal, from after the end
 * of the original's table. */
static uint8_t bcd_add(uint8_t a, uint8_t b, uint8_t *carry)
{
    uint16_t t = (uint16_t)a + b + *carry;
    uint8_t fix = 0;

    if ((t & 15) > 9 || (uint8_t)((a & 15) + (b & 15) + *carry) > 15)
        fix = 6;
    *carry = t > 0x99;
    if (*carry)
        fix |= 0x60;
    return (uint8_t)t + fix;
}

/* DEC and DAA. */
static uint8_t bcd_less(uint8_t v)
{
    uint8_t t = v - 1, fix = 0;

    if (!(v & 15) || (t & 15) > 9)
        fix = 6;
    if (t > 0x99)
        fix |= 0x60;
    return t - fix;
}

static void score_add(uint16_t n)
{
    uint8_t c = 0;

    game.score[2] = bcd_add(game.score[2], (uint8_t)n, &c);
    game.score[1] = bcd_add(game.score[1], (uint8_t)(n >> 8), &c);
    game.score[0] = bcd_add(game.score[0], 0, &c);
}

/* What a hit counts for: rec_what is a count, rec_score has the score and the direction. */
static void count_hit(void)
{
    uint8_t c = 0, *p, v;

    if (!rec_what && !rec_score)
        return;
    if (rec_what == 7) {
        if (rec_score & 8)
            ++game.damage;
        else if (game.damage)
            --game.damage;
    } else {
        p = (uint8_t *)game.left + rec_what;    /* 4 and up are what comes after it in game_t */
        v = bcd_less(*p);
        if (rec_score & 8)
            v = bcd_add(v, 2, &c);
        *p = v >= 0x99 ? 0 : v;
    }
    v = (rec_score & 7) << 1;
    if (rec_what == 7) {            /* a fault of the original: this score comes from the pictures of the ground */
        p = &odd_scores[(uint8_t)((rec_page - ODD_FIRST) << 4) + v];
        score_add((uint16_t)p[0] << 8 | p[1]);
    } else
        score_add((uint16_t)LEV(H_SCORES + v) << 8 | LEV(H_SCORES + v + 1));
    sound(rec_sound);
}

/* --- things ----------------------------------------------------------------*/

/* Byte 7 of `type` gives the thing the group of this moment. */
static uint8_t spawn(uint8_t type)
{
    obj_t *o = objs;
    uint8_t n, *to;
    uint16_t r;

    for (n = N_OBJ; o->frame != GONE; ++o)
        if (!--n)
            return 0;
    r = record(type & 0x7F);
    if (!r)
        return 0;
    to = (uint8_t *)o;
    for (n = 7; n; --n)
        *to++ = LEV(r++);
    o->plane = LEV(r);
    o->hits = LEV(r + 1);
    o->harm = LEV(r + 2);
    o->script = r + 3;
    if (type & 0x80)
        o->group = game.group;
    o->turns = 0;
    return 1;
}

/* It is hit, and becomes its next record. */
static void convert(obj_t *o)
{
    uint8_t n = o->next, v;
    uint16_t r;

    rec_what = rec_score = 0;
    if (n == 0xFF)
        return;
    if (n & 0x80)
        n = (n & 0x7F) + (random7(R_HIT) & 1);
    r = record(n);
    if (!r)
        return;
    o->frame = LEV(r);
    o->x = (o->x + LEV(r + 1)) & 0xFC;
    o->y = (o->y + LEV(r + 2)) & 0xF8;
    o->dx = o->dy = 0;
    o->time = LEV(r + 3);
    o->next = 0xFF;
    v = LEV(r + 4);
    rec_what = v >> 4;
    rec_score = v & 15;
    rec_sound = LEV(r + 5);
    o->script = r + 6;
    rec_page = (uint8_t)(o->script >> 8);
}

static void convert_group(uint8_t g)
{
    obj_t *o = objs;
    uint8_t n;

    for (n = N_OBJ; n; --n, ++o)
        if (o->frame != GONE && o->group == g)
            convert(o);
}

static void gone(obj_t *o)
{
    o->frame = GONE;
    o->group = o->turns = o->fires = 0;
}

static void move(obj_t *o)
{
    uint8_t x, op;
    uint16_t s;

    if (o->turns)
        o->frame ^= 1;
    x = o->x + o->dx;
    if (o->hits & 0x80)
        return;
    if (!--o->time) {
        s = o->script;
        for (;;) {
            op = LEV(s);
            if (op < 0xF9) {
                o->frame = op;
                o->dx = LEV(s + 1);
                o->dy = LEV(s + 2);
                op = LEV(s + 3);
                o->time = op & 0x7F;
                o->turns = op & 0x80 ? o->time : 0;
                o->script = s + 4;
                break;
            }
            if (op >= 0xFE) {
                if (op == 0xFE)
                    ++game.hostages;
                gone(o);
                return;
            }
            ++s;
            switch (op) {
            case 0xF9:
                game.asked = LEV(s);
                break;
            case 0xFA:
                o->fires = LEV(s);
                break;
            case 0xFB:
                x = LEV(s);
                ++s;
                o->y = LEV(s);
                break;
            case 0xFC:
                game.type = LEV(s);
                spawn(game.type);
                break;
            default:
                o->next = LEV(s);
            }
            ++s;
        }
    }
    o->x = x;
    x = o->y + o->dy;
    if (x >= 0xC0)
        gone(o);
    else
        o->y = x;
}

/* --- who comes -------------------------------------------------------------*/

/* 0 when none of this kind is left to come. */
static uint8_t may_come(uint8_t type)
{
    if (type >= 0x13)
        return 1;
    if (!type)
        return game.left[3];
    if (type >= 0x11)
        return game.left[2];
    if (type < game.men_from)
        return 1;
    return game.left[1];
}

static void come(void)
{
    uint8_t n, t, k;
    uint16_t p;

    if (++game.pace < LEV(H_PACE + (game.clock >> 3)))
        return;
    game.pace = 0;
    ++game.wave;
    if (!game.late) {
        p = H_INIT;
        for (n = N_INIT; n; --n, p += 2)
            if (LEV(p) == game.wave) {
                t = LEV(p + 1);
                if (may_come(t))
                    spawn(t);
                break;
            }
    }
    t = LEV(H_RANDOM + (random7(R_SPAWN) & 0x3F));
    if (!may_come(t & 0x7F))
        return;
    if (!(t & 0x80)) {
        game.type = t;
        spawn(t);
        return;
    }
    k = 0;                          /* a thing of two or three parts needs three places */
    for (n = 0; n != N_OBJ; ++n)
        if (objs[n].frame == GONE)
            ++k;
    if (k < 3)
        return;
    spawn(t);
    game.type = t + 1;
    spawn(t + 1);
    if (t == 0x82) {
        game.type = 0x84;
        spawn(0x84);
    }
}

/* --- the player ------------------------------------------------------------*/

static uint8_t size_high, size_wide;

static void size_of(uint8_t frame)
{
    uint16_t a = H_SPRITES + ((uint16_t)frame << 2) + 2;

    size_high = LEV(a);             /* half of its rows */
    size_wide = LEV(a + 1);         /* in 2 pixels */
}

static uint8_t inside(uint8_t from, uint8_t size, uint8_t at)
{
    return from < at && (uint8_t)(from + size) >= at;
}

static void shoot(void)
{
    obj_t *o = objs + N_OBJ;
    uint8_t n, g, x = (game.sight_x << 2) + 6, y = (game.sight_y + 1) << 3;

    if (mouse_on) {
        x = (mouse_x >> 1) + 25;    /* one more, for inside() */
        y = mouse_y + 33;
    }
    for (n = N_OBJ; n; --n) {
        --o;
        if (o->frame == GONE)
            continue;
        size_of(o->frame);
        if (!inside(o->x, size_wide, x) || !inside(o->y, size_high << 1, y))
            continue;
        if (o->next == 0x3C || o->next == 0xFF)
            return;
        game.sight_hit = 6;
        if (--o->hits)
            return;
        g = o->group;
        convert(o);
        count_hit();
        if (g)
            convert_group(g);
        return;
    }
}

static uint8_t less(uint8_t a, uint8_t b)
{
    return a < b ? 0 : a - b;
}

/* A fault of the original: after each hit it looks for the next thing at another place, which
 * is what the hit left in the registers. So a grenade calls this 16 times. */
static void blast(void)
{
    obj_t *o = objs;
    uint8_t n, g;

    aim_x = game.sight_x << 2;
    aim_y = (game.sight_y + 1) << 3;
    if (mouse_on) {
        aim_x = (mouse_x >> 1) + 19;
        aim_y = mouse_y + 33;
    }
    for (n = N_OBJ; n; --n, ++o) {
        if (o->frame == GONE)
            continue;
        size_of(o->frame);
        if (!inside(less(o->x, 0x20), (size_wide + 0x18) << 1, aim_x) || !inside(less(o->y, 0x1E), size_high + 0x3C, aim_y))
            continue;
        if (o->next == 0xFF)
            continue;
        g = o->group;
        convert(o);
        aim_x = (uint8_t)o->script;
        aim_y = rec_page;
        count_hit();
        if (g) {
            convert_group(g);
            aim_x = 0x10;
            aim_y = 0;
        }
    }
}

static void player(uint8_t c)
{
    uint8_t n;

    if (c & C_UP && game.sight_y != 4)
        --game.sight_y;
    if (c & C_DOWN && game.sight_y != 0x16)
        ++game.sight_y;
    if (c & C_LEFT && game.sight_x != 6)
        --game.sight_x;
    if (c & C_RIGHT && game.sight_x != 0x1B)
        ++game.sight_x;
    if (game.sight_hit != 1)
        --game.sight_hit;

    if (c & C_FIRE) {
        n = 1;
        if (!game.power) {
            game.trigger = (game.trigger + 1) & 3;
            if (!game.trigger) {
                if (game.bullets)
                    --game.bullets;
                else if (game.magazines) {
                    --game.magazines;
                    game.bullets = CLIP;
                } else
                    n = 0;
            }
        }
        if (n) {
            sound(9);
            shoot();
        }
    }
    if (!(c & C_GRENADE))
        game.held = 0;
    else if (!game.held) {
        game.held = 1;
        if (game.grenades) {
            --game.grenades;
            for (n = 16; n; --n)
                blast();
        }
    }
}

/* --- the start of a pass ---------------------------------------------------*/

static void harm(void)
{
    obj_t *o = objs;
    uint8_t n, v;

    if (!++game.group)
        ++game.group;
    if (game.power)
        ++game.power;
    if (game.grenades >= 8)
        game.grenades = 7;
    if (!game.magazines && !game.bullets && !--game.relief) {
        game.bullets = 2;           /* nothing to shoot with: a gift comes */
        game.relief = 0x24;
        game.type = 0x15;
        spawn(0x15);
        spawn(game.group);          /* a fault of the original: the count, as if it was a type */
    }
    for (n = N_OBJ; n; --n, ++o)
        if (!(o->frame & 0x80) && o->fires & 1) {
            game.harm_heard = 8;
            v = game.fire_sum + o->harm;
            if (v < o->harm)
                ++game.damage;
            game.fire_sum = v;
        }
    if (game.got_drink) {
        game.damage = less(game.damage, 6);
        game.got_drink = 0;
    }
    if (game.got_blast) {
        game.got_blast = 0;
        for (n = N_OBJ, o = objs; n; --n, ++o)
            if (!(o->frame & 0x80)) {
                convert(o);
                count_hit();
            }
    }
    if (game.got_magazine) {
        game.got_magazine = 0;
        ++game.magazines;
    }
    if (game.magazines > 9)
        game.magazines = 9;
}

static uint8_t pass(uint8_t c)
{
    obj_t *o = objs;
    uint8_t n;

    n_sounds = 0;
    harm();
    if (game.loud != 0xFF) {
        if (game.loud_time)
            --game.loud_time;
        else
            game.loud = 0xFF;
    }
    for (n = N_OBJ; n; --n, ++o)
        if (!(o->frame & 0x80))
            move(o);
    game.beat ^= 1;
    if (game.beat) {
        if (game.harm_heard)
            sound(8);
        game.harm_heard = 0;
    }
    if (game.asked) {
        sound(game.asked);
        game.asked = 0;
    }
    come();
    LEV(H_RANDOM + 0x3F) = (random7(R_GIFT) & 7) + 0x13;
    game.check = (game.check + 1) & 0x1F;
    if (!game.check && !(game.left[1] | game.left[2] | game.left[3]))
        return END_STAGE;
    if (++game.phase >= 8) {
        game.phase = 0;
        if (!++game.clock)
            game.late = 1;
        if (LEV(HEAD(0xFFFD) + 6) == 0x35)      /* the stage says which way the map goes */
            --game.map;
        else
            ++game.map;
    }
    player(c);
    return game.damage >= MAX_DAMAGE ? END_DEAD : END_NONE;
}

/* --- starts ----------------------------------------------------------------*/

static void clear(uint8_t *p, uint8_t n)
{
    do
        *p++ = 0;
    while (--n);
}

static void new_stage(void)
{
    obj_t *o = objs;
    uint8_t n, *p;
    uint16_t a;

    for (n = N_OBJ; n; --n, ++o) {
        clear((uint8_t *)o, sizeof(obj_t));
        o->frame = GONE;
    }
    game.fire_sum = game.got_drink = game.got_blast = game.got_magazine = 0;
    game.clock = game.late = game.wave = game.group = game.type = 0;
    game.pace = game.phase = game.power = 0;
    game.relief = 0x24;
    game.loud = 0xFF;
    game.sight_hit = 1;
    game.sight_x = 0x10;
    game.sight_y = 0x0D;
    game.map = LEV(HEAD(0xFFFB) + 9);
    game.damage = less(game.damage, 4);
    game.men_from = 5;
    if (game.stage == 5) {
        a = H_INIT + 1;             /* a hostage of the camp each, and the others are not there */
        for (n = 0; n != 5; ++n, a += 2)
            LEV(a) = n < game.hostages ? 0x1E : 0x1D;
        p = (uint8_t *)objs;
        for (n = 0; n != 32; ++n)
            *p++ = lev_end[7 + n];
        game.men_from = 3;
    }
    game.hostages = 0;
    for (n = 0; n != 3; ++n)
        game.left[n + 1] = LEV(H_COUNTS + n);
}

uint8_t rules_part(uint8_t what, uint16_t n)
{
    switch (what) {
    case RULES_NEW:
        clear((uint8_t *)&game, sizeof game);
        /* go on */
    case RULES_ARM:
        game.bullets = CLIP;
        game.grenades = 5;
        game.magazines = 7;
        break;
    case RULES_STAGE:
        new_stage();
        break;
    case RULES_PASS:
        return pass((uint8_t)n);
    case RULES_SCORE:
        score_add(n);
        break;
    case RULES_AGAIN:
        if (game.grenades + 2 < 7)
            game.grenades += 2;
        if (game.magazines + 3 < 9)
            game.magazines += 3;
        break;
    }
    return 0;
}
