/* The way of the game. The texts are the original's, by their addresses. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/tune.h"
#include "rules/rules.h"
#include "view/view.h"
#include "flow.h"

#define TEXT_NAME    0x5CD8         /* the name of the game */
#define TEXT_RIGHTS  0x5CE8         /* a colour, then small letters */
#define TEXT_MENU    0x5D02
#define TEXT_KEYS    0x7B3D         /* for each control: its place, then its name */
#define KEY_TABLES   0x7B5D         /* 6 pairs for each: keyboard, Sinclair 1, cursor, Kempston */
#define TEXT_BEGIN   0x7DE6
#define TEXT_RESCUE  0x7DFF
#define TEXT_LOST    0x7E14
#define TEXT_MAP     0x7E5E         /* a colour, then small letters */
#define TEXT_STAGES  0x7E6C
#define TEXT_ROUND   0x7ECD
#define TEXT_CLEARED 0x7F0F
#define TEXT_AGAIN   0x9FC5
#define TEXT_MADE    0x890D         /* two texts, then two names in big letters */
#define TEXT_MADE_2  0x8921
#define NAME_1       0x8930
#define NAME_2       0x893D
#define TEXT_TUNES   0x8946         /* a text and a name */
#define NAME_3       0x8957

static uint8_t by_choice;           /* 1: key 1 takes the player's own keys */

/* --- texts -----------------------------------------------------------------*/

static void text(uint16_t a, uint8_t row, uint8_t col, uint8_t colour)
{
    text_row = row;
    text_col = col;
    text_look = LOOK_TALL;
    text_colour = colour;
    view_do(VIEW_TEXT, a);
}

static void small(uint16_t a, uint8_t row, uint8_t col)
{
    text_row = row;
    text_col = col;
    text_look = LOOK_SMALL;
    text_colour = orig_byte(a) & 7;
    view_do(VIEW_TEXT, a + 1);
}

static void area(uint8_t row, uint8_t col, uint8_t wide, uint8_t high)
{
    box.row = row;
    box.col = col;
    box.wide = wide;
    box.high = high;
}

static void clear_play(void)
{
    area(0, 0, COLS_PLAY, ROWS_ALL);
    view_do(VIEW_CLEAR, 0);
}

void clear_all(void)
{
    area(0, 0, 32, ROWS_ALL);
    view_do(VIEW_CLEAR, 0);
}

/* All of the play area goes through the eight colours, 6 frames each. */
static void colours_up(void)
{
    uint8_t c;

    area(0, 0, COLS_PLAY, 20);
    for (c = 0; c != 8; ++c) {
        view_do(VIEW_PAINT, c);
        wait_50(6);
    }
}

static void colours_down(void)
{
    uint8_t c;

    area(0, 0, COLS_PLAY, 20);
    for (c = 8; c; --c) {
        view_do(VIEW_PAINT, c - 1);
        wait_50(6);
    }
    clear_play();
}

static void colours_through(void)
{
    colours_up();
    wait_50(50);
    colours_down();
}

static void tune_whole(uint8_t n)
{
    music(n);
    while (music_plays())
        ;
    music_off();
}

/* --- before the menu -------------------------------------------------------*/

static void name(uint16_t a, uint8_t row, uint8_t col)
{
    text_row = row;
    text_col = col;
    view_do(VIEW_BIG, a);
}

static void title(void)
{
    uint8_t n, k;

    rules_do(RULES_NEW, 0);
    view_do(VIEW_PANEL, 0);
    wait_50(45);
    for (n = 0; n != 4; ++n) {
        view_do(VIEW_TITLE, n);
        wait_50(45);
        for (k = 7; k; --k) {
            view_do(VIEW_FADE, k - 1);
            wait_50(7);
        }
        view_do(VIEW_OFF, 0);
        wait_50(45);
    }
    clear_all();
    wait_50(45);

    view_do(VIEW_BIG, 0);
    text(TEXT_MADE, 3, 10, 7);
    text(TEXT_MADE_2, 13, 12, 5);
    name(NAME_1, 9, 3);
    name(NAME_2, 19, 7);
    key_wait();
    clear_all();
    wait_50(45);
    view_do(VIEW_BIG, 0);
    text(TEXT_TUNES, 6, 12, 7);
    name(NAME_3, 12, 3);
    key_wait();
    clear_all();
    wait_50(45);
}

void header(void)
{
    clear_all();
    text(TEXT_NAME, 1, 9, 7);
    small(TEXT_RIGHTS, 23, 4);
}

/* --- the menu --------------------------------------------------------------*/

static void keys_take(uint16_t a, uint8_t n, uint8_t stick)
{
    uint8_t k;

    for (k = 0; k != n; ++k) {
        keys_of[k].row = stick ? 0 : orig_byte(a);
        keys_of[k].bits = orig_byte(a + 1);
        a += 2;
    }
}

static uint8_t key_find(key_t *k)
{
    uint8_t row = 0xFE, b;

    do {
        b = ~z80_inp((uint16_t)row << 8 | 0xFE) & 0x1F;
        if (b) {
            k->row = row;
            k->bits = b & (uint8_t)-b;
            return 1;
        }
        row = row << 1 | 1;
    } while (row != 0xFF);
    return 0;
}

/* WORKAROUND(z88dk bank-array-integer-range): the pointer is there because z80asm warns "integer
 * range" for an index into an array of a 16K bank. The plain form has none. */
static key_t own_body[CONTROLS];
static key_t *const own = own_body;

static void keys_ask(void)
{
    uint8_t n, k, col;
    uint16_t a = TEXT_KEYS;
    key_t key;

    clear_all();
    for (n = 0; n != CONTROLS; ++n) {
        area(7, 10, 14, 10);
        view_do(VIEW_CLEAR, 0);
        col = orig_byte(a++) & 31;
        text(a, 10, col, 7);
        while (orig_byte(a++) < 0x80)
            ;
        keys_up();
        for (;;) {
            if (!key_find(&key))
                continue;
            for (k = 0; k != n; ++k)
                if (own[k].row == key.row && own[k].bits == key.bits)
                    break;
            if (k == n)
                break;
        }
        own[n] = key;
    }
    keys_up();
    wait_50(40);
    by_choice = 1;
}

/* The original's fourth line is another joystick. Here it is the mouse. */
static void mouse_line(void)
{
    own_text[0] = 'M';
    own_text[1] = 'O';
    own_text[2] = 'U';
    own_text[3] = 'S';
    own_text[4] = 'E';
    own_text[5] = ' ' | 0x80;
    text(OWN_TEXT, 13, 13, 7);
}

static void menu(void)
{
    uint8_t k, n;

    mouse_on = 0;
    music(TUNE_MENU);
    for (;;) {
        header();
        text(TEXT_MENU, 7, 10, 7);
        mouse_line();
        keys_up();
        for (;;) {
            k = ~z80_inp(0xF7FE) & 0x1F;
            if (k & 1) {
                if (by_choice)
                    for (n = 0; n != CONTROLS; ++n)
                        keys_of[n] = own[n];
                else
                    keys_take(KEY_TABLES, CONTROLS, 0);
                break;
            }
            if (k & 2) {
                keys_take(KEY_TABLES + 12, CONTROLS, 0);
                break;
            }
            if (k & 4) {                /* SPACE throws, as the table says */
                keys_take(KEY_TABLES + 36, CONTROLS, 1);
                keys_of[CONTROLS - 1].row = orig_byte(KEY_TABLES + 46);
                break;
            }
            if (k & 8) {
                mouse_on = 1;
                mouse.x = 92;
                mouse.y = 72;
                mouse.primed = 0;
                controls();
                break;
            }
            if (k & 16)
                break;
        }
        if (!(k & 15)) {
            keys_ask();
            continue;
        }
        music_off();
        return;
    }
}

/* --- a stage ---------------------------------------------------------------*/

static uint8_t cheat;

static uint8_t give_up(void)
{
    return key_down(0xFD, 0x10) && key_down(0xDF, 0x04) && key_down(0xFE, 0x10) && key_down(0xFB, 0x04) && key_down(0xDF, 0x08) && key_down(0xDF, 0x01);
}

static void digit_put(uint16_t a, uint8_t n)
{
    a -= 0x4000;
    ZXN_WRITE_MMU0(PAGE_ORIG + (uint8_t)(a >> 13));
    *(uint8_t *)(a & 0x1FFF) = '0' + n;
}

/* The list of stages up to this one, and what is to do. */
static void briefing(void)
{
    uint8_t rows = (game.stage + 1) * 3, n;

    clear_play();
    text(TEXT_STAGES, 5, 2, 0);
    area(0, 0, COLS_PLAY, ROWS_ALL);
    view_do(VIEW_PAINT, 0);
    small(TEXT_MAP, 2, 5);
    if (game.stage) {
        area(2, 0, COLS_PLAY, rows);
        view_do(VIEW_PAINT, 7);
    }
    area(2 + rows, 0, COLS_PLAY, 3);
    for (n = 0; n != 17; ++n) {
        view_do(VIEW_PAINT, n & 1 ? 7 : 2);
        wait_50(8);
        if (give_up())
            cheat = 1;
    }
    wait_50(25);
    clear_play();
    text(*(uint16_t *)&lev_end[0x27], 5, 0, 7);
    colours_through();
    digit_put(0x7EF4, game.grenades);
    digit_put(0x7EE5, game.magazines);
    text(TEXT_ROUND, 5, 3, 7);
    colours_through();
}

/* Q, W, E, R and T together. */
static void pause(void)
{
    if ((z80_inp(0xFBFE) & 0x1F) == 0)
        key_wait();
}

static uint8_t play(void)
{
    uint16_t next, now;
    uint8_t end = END_NONE;

    view_do(VIEW_STAGE, 0);
    next = ticks_now();
    for (;;) {
        now = ticks_now();
        if ((int16_t)(now - next) >= TICKS_PASS * 4)    /* after a pause */
            next = now - TICKS_PASS;
        while ((int16_t)(now - next) >= TICKS_PASS) {
            end = rules_do(RULES_PASS, controls());
            sound_pass();
            view_do(VIEW_PASS, 0);
            next += TICKS_PASS;
            if (cheat && key_down(0xFB, 0x10))
                end = END_STAGE;
            if (end)
                return end;
            view_do(VIEW_COUNTS, 0);
            pause();
        }
        now -= next;
        view_do(VIEW_FRAME, now);
    }
}

static void stage_done(void)
{
    uint16_t a;
    uint8_t n;

    music_off();
    for (n = 7; n; --n) {
        view_do(VIEW_FADE, n - 1);
        wait_50(12);
    }
    view_do(VIEW_OFF, 0);
    clear_play();
    text(TEXT_CLEARED, 7, 0, 7);
    colours_up();
    tune_whole(TUNE_DONE);
    for (a = 0; a != 2000; ++a) {       /* a bonus of 5, 2000 times */
        rules_do(RULES_SCORE, 5);
        if (a % 28 == 0) {
            view_do(VIEW_COUNTS, 0);
            frame_wait();
        }
    }
    view_do(VIEW_COUNTS, 0);
    colours_down();

    ++game.stage;
    a = *(uint16_t *)&lev_end[0x29];
    if (game.stage == 6) {
        if (!game.hostages)
            a += 0x5E;                  /* another text: nobody is saved */
        else
            lev[*(uint16_t *)&lev_end[5] - LEV_FIRST] = '0' + game.hostages;
    }
    n = orig_byte(a);
    text(a + 1, 6, n, 7);
    colours_up();
    if (game.stage == 6) {
        music(TUNE_MENU);
        key_wait();
        music_off();
    }
    wait_50(50);
    colours_down();
}

/* 1 when the player goes on. Only once in a game. */
static uint8_t again(void)
{
    uint8_t n;
    uint16_t t;

    music_off();
    for (n = 7; n; --n)
        view_do(VIEW_CRUMBLE, n);
    view_do(VIEW_OFF, 0);
    clear_play();
    text(TEXT_LOST, 6, 1, 7);
    colours_up();
    tune_whole(TUNE_DEAD);
    colours_down();
    keys_up();
    rules_do(RULES_AGAIN, 0);
    if (game.continued)
        return 0;
    game.continued = 1;
    text(TEXT_AGAIN, 8, 7, 7);
    for (n = 10; n; --n) {
        own_text[0] = ('0' + n - 1) | 0x80;
        text(OWN_TEXT, 12, 11, 6);
        t = ticks_now() + 225;
        while ((int16_t)(ticks_now() - t) < 0)
            if (key_any() || controls() & C_FIRE) {
                clear_play();
                return 1;
            }
    }
    return 0;
}

static void new_game(void)
{
    uint8_t end;

    rules_do(RULES_NEW, 0);
    cheat = 0;
    clear_all();
    view_do(VIEW_PANEL, 0);
    text(TEXT_BEGIN, 8, 1, 7);
    colours_up();
    tune_whole(TUNE_START);
    colours_down();
    for (;;) {
        load_stage();
        briefing();
        view_do(VIEW_ICONS, 0);
        text(TEXT_RESCUE, 21, 1, 7);
        rules_do(RULES_STAGE, 0);
        view_do(VIEW_COUNTS, 0);
        end = play();
        if (end == END_DEAD) {
            if (!again())
                return;
            game.damage = 0;
            continue;
        }
        stage_done();
        if (game.stage == 6)
            return;
        if (game.stage == 3)
            game.damage = 0;
        if (game.stage == 4)
            rules_do(RULES_ARM, 0);
    }
}

void *flow_run(void)
{
    if (!load_all()) {
        ZXN_NEXTREG(0x4A, 0xE0);        /* red: the card failed */
        intrinsic_di();
        intrinsic_halt();
    }
    machine_on();
    view_do(VIEW_ON, 0);
    scores_new();
    title();
    for (;;) {
        menu();
        new_game();
        scores_end();
    }
}
