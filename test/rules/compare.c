/* The rules beside the original's own code. compare MEMORY STAGE SEED PASSES [OUT]
 * Both get the same keys and random numbers. After each pass all things and counts must be equal. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"
#include "z80.h"

uint8_t rules_part(uint8_t what, uint16_t n);

static unsigned seed, streams[2][3];
static u8 keys;
static int asked[2][64], n_asked[2], lost;

static u8 rnd(int who, int where)
{
    unsigned *s = &streams[who][where];
    *s = *s * 1103515245u + 12345u;
    return *s >> 16 & 127;
}
uint8_t random7(uint8_t where) { return rnd(1, where); }
static u8 read_r(void)
{
    if (Z.pc >= 0xA05F && Z.pc < 0xA0B1) return rnd(0, R_HIT);
    if (Z.pc >= 0x9C29 && Z.pc < 0x9C40) return rnd(0, R_SPAWN);
    if (Z.pc >= 0x9C85 && Z.pc < 0x9C8E) return rnd(0, R_GIFT);
    return 0;
}
/* The six controls are on the keys 1 to 5 and 0. */
static u8 port_in(u16 p)
{
    static const u8 bit[6] = { C_UP, C_DOWN, C_LEFT, C_RIGHT, C_FIRE, C_GRENADE };
    u8 v = 0xFF; int i;
    if (p & 1) return 0xFF;
    if (!(p & 0x0800)) for (i = 0; i < 5; ++i) if (keys & bit[i]) v &= ~(1 << i);
    if (!(p & 0x1000)) if (keys & C_GRENADE) v &= ~1;
    return v;
}
/* From the start of a pass to the next. Returns 0 at another end. */
static int original(void)
{
    long n = 0;
    do {
        if (M[Z.pc] == 0x77 && Z.r[H] >= 0x98 && Z.r[H] < 0x9B && (Z.pc >= 0xA599 && Z.pc < 0xA83D || Z.pc >= 0x9A00 && Z.pc < 0x9AB6))
            lost = 1;                       /* a picture goes over the end of the screen, into the things */
        step1();
        if (Z.halted) Z.halted = 0;
        if (Z.pc == 0xAF9E) asked[0][n_asked[0]++ & 63] = Z.r[B];
        if (Z.pc == 0xA01F + 2 && Z.r[A] > 60) lost = 1;    /* a number with no record: it reads any bytes */
        if (Z.pc == 0x9CA4) return END_STAGE + 1;
        if (Z.pc == 0x9F54 || Z.pc == 0x7F79) return END_DEAD + 1;
        if (++n > 4000000) return 9;
    } while (Z.pc != 0x9AD1);
    return END_NONE + 1;
}

int main(int c, char **v)
{
    int stage = atoi(v[2]), passes = atoi(v[4]), n, i, k, e, mine, bad = 0;
    FILE *f = fopen(v[1], "rb");
    static const struct { u16 at; const char *name; u8 *to; } same[] = {
        { 0x9AB6, "score", game.score }, { 0x9AB7, "score", game.score + 1 }, { 0x9AB8, "score", game.score + 2 }, { 0x9ABA, "hostages", &game.hostages },
        { 0x9ABD, "men", game.left + 1 }, { 0x9ABE, "helicopters", game.left + 2 }, { 0x9ABF, "cars", game.left + 3 }, { 0x9AC0, "grenades", &game.grenades },
        { 0x9AC1, "magazines", &game.magazines }, { 0x9AC2, "power", &game.power }, { 0x9AC3, "damage", &game.damage }, { 0x9AC4, "fire_sum", &game.fire_sum },
        { 0x9AC5, "drink", &game.got_drink }, { 0x9AC6, "blast", &game.got_blast }, { 0x9AC7, "got_magazine", &game.got_magazine }, { 0x9AC8, "clock", &game.clock },
        { 0x9AC9, "late", &game.late }, { 0x9ACA, "wave", &game.wave }, { 0x9ACB, "group", &game.group }, { 0x9ACD, "relief", &game.relief },
        { 0xA28C, "bullets", &game.bullets }, { 0x9E60, "sight_x", &game.sight_x }, { 0x9E61, "sight_y", &game.sight_y }, { 0x9EA6, "sight_hit", &game.sight_hit },
        { 0x9DBF, "phase", &game.phase } };
    static const u16 map_at[6] = { 0xE1B9, 0xE39C, 0xE15B, 0xE279, 0xE14F, 0xE103 };

    seed = atoi(v[3]);
    if (!f || fread(M, 1, 65536, f) != 65536) return 2;
    fclose(f);
    for (k = 0; k < 2; ++k) for (i = 0; i < 3; ++i) streams[k][i] = seed * 77 + i * 1013 + 1;
    memcpy(lev, M + LEV_FIRST, LEV_SIZE);
    memcpy(lev_end, M + END_FIRST, 64);
    for (i = 0; i < 128; ++i) odd_scores[i] = M[(u16)((M[0xFFF3] | M[0xFFF4] << 8) + ((ODD_FIRST + (i >> 4)) << 8) + (i & 15))];
    for (i = 0; i < 10; ++i) {
        u16 a = M[0xB092 + 2 * i] | M[0xB093 + 2 * i] << 8;
        sound_time[i] = M[a]; sound_last[i] = M[a + 16];
    }
    rules_part(RULES_NEW, 0);
    game.stage = stage;
    game.hostages = seed % 6;
    /* the original starts the stage at 0x78E3, after the fades */
    M[0x9AB9] = stage; M[0x9ABA] = seed % 6; M[0x9AC0] = 5; M[0x9AC1] = 7; M[0xA28C] = 0x20;
    for (i = 0; i < 6; ++i) {                       /* the keys, as the menu writes them */
        static const u8 row[6] = { 0xF7, 0xF7, 0xF7, 0xF7, 0xF7, 0xEF }, bit[6] = { 1, 2, 4, 8, 16, 1 };
        u16 a = 0xA525 + 8 * i;
        M[a] = row[i]; M[a + 2] = 0xFE; M[a + 3] = 0; M[a + 5] = bit[i];
    }
    M[0x9F43] = 0xFF;
    Z.sp = 0xB3AE; Z.pc = 0x78C1;
    M[0xA230] = 0xE1; M[0xA231] = 0x23; M[0xA232] = 0xE5; M[0xA233] = 0xC9;     /* a wait: go on at once */
    M[0xA932] = 0xC9;                                                           /* no music */
    for (n = 0; Z.pc != 0x9DBB; ++n) {
        step1();
        if (Z.halted) Z.halted = 0;
        if (n > 200000000) return 3;
    }
    if (c > 5) {                            /* the memory at the start of the stage, for ground.c */
        f = fopen(v[5], "wb");
        fwrite(M, 1, 65536, f);
        fclose(f);
        return 0;
    }
    rules_part(RULES_STAGE, 0);
    if ((e = original()) != 1) return 4;    /* it starts in the middle of a pass: 0x9DBB */
    game.phase = 1;
    if (seed & 1 << 4) { M[0x9AC2] = 1; game.power = 1; }
    for (n = 0; n < passes; ++n) {
        if (n % 7 == 0) keys = rand() >> 8 & 0x3F;
        if (seed % 3 == 0) keys &= ~C_FIRE;
        n_asked[0] = 0;
        e = original() - 1;
        if (lost) { e = -1; break; }
        mine = rules_part(RULES_PASS, keys);
        if (e == 8) { printf("the original hangs at %04x\n", Z.pc); return 5; }
        for (i = 0; i < 16; ++i) {
            u8 *a = M + 0x9800 + 16 * i, *b = (u8 *)&objs[i];
            for (k = 0; k < 15; ++k) if (a[k] != b[k] && !(a[0] == 0xFF && b[0] == 0xFF)) {
                printf("stage %d seed %u pass %d thing %d byte %d: %02x, original %02x\n", stage, seed, n, i, k, b[k], a[k]);
                ++bad;
            }
        }
        for (i = 0; i < (int)(sizeof same / sizeof *same); ++i) if (M[same[i].at] != *same[i].to) {
            printf("stage %d seed %u pass %d %s: %02x, original %02x\n", stage, seed, n, same[i].name, *same[i].to, M[same[i].at]);
            ++bad;
        }
        if (M[map_at[stage]] != game.map) { printf("pass %d map %02x %02x\n", n, game.map, M[map_at[stage]]); ++bad; }
        if (n_asked[0] != n_sounds) { printf("pass %d sounds %d, original %d\n", n, n_sounds, n_asked[0]); ++bad; }
        else for (i = 0; i < n_sounds; ++i) if (asked[0][i] != sounds[i]) { printf("pass %d sound %d %d\n", n, sounds[i], asked[0][i]); ++bad; }
        if (e != mine) { printf("stage %d seed %u pass %d ends %d, original %d\n", stage, seed, n, mine, e); ++bad; }
        if (bad) return 1;
        if (e == END_STAGE) break;
        if (n % 40 == 39 && seed & 8) { M[0x9AC3] = game.damage = 0; M[0x9AC1] = game.magazines = 7; M[0x9AC0] = game.grenades = 5; }
        if (e == END_DEAD) break;
    }
    printf("stage %d seed %u: %d passes equal, score %02x%02x%02x, end %d%s\n", stage, seed, n, game.score[0], game.score[1], game.score[2], e, lost ? ", the original writes over itself" : "");
    return 0;
}
