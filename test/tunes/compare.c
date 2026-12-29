/* The tunes and effects beside the original's own player: compare MEMORY
 * After each step, what goes to the AY must be equal. */
#include <stdio.h>
#include <string.h>
#include "../../src/game/tune.h"
static unsigned char reg[16], chip[16];
static void out_(unsigned p, unsigned v) { if ((p >> 8) == 0xFF) chip[0] = v & 15; else if ((p >> 8) == 0xBF) reg[chip[0]] = v; }
#define PORT_OUT(p, v) out_(p, v)
#include "../rules/z80.h"
static u8 port_in(u16 p) { (void)p; return 255; }
static u8 read_r(void) { return 0; }
uint8_t *tune_data;
static u8 image[65536];
static void call(u16 a) { Z.sp = 0xB3AE; push(0x0001); Z.pc = a; while (Z.pc != 1) {
        /* OUTD: B counts down first, and the port has the new B */
        if (M[Z.pc] == 0xED && M[(u16)(Z.pc + 1)] == 0xAB) { u16 hl = Z.r[H] << 8 | Z.r[L]; --Z.r[B]; reg[chip[0]] = M[hl]; --hl; Z.r[H] = hl >> 8; Z.r[L] = hl; Z.pc += 2; }
        else step1(); } }

static int run(int tune, int effect, int at, int steps)
{
    int n, k, random = image[(image[0xB092 + 2 * effect] | image[0xB093 + 2 * effect] << 8) + 15];
    memcpy(M, image, 65536); memset(reg, 0, 16);
    tune_reset();
    if (tune >= 0) { Z.r[C] = tune; call(0xA94A); tune_start(tune); }
    for (n = 0; n < steps; ++n) {
        if (n == at) { Z.r[A] = effect; call(0xAF95); effect_start(effect); }
        call(0xA9FF); tune_step();
        if (!M[0xAF76] && !M[0xAF77]) {
            if (tune_on) { printf("tune %d step %d: the original is silent\n", tune, n); return 1; }
            break;
        }
        for (k = 0; k < 11; ++k) if (reg[k] != ay[k] && !(at >= 0 && random && (k < 2 || k == 6)) && !(tune < 0 && k == 9))    /* the second voice is off */
         {
            printf("tune %d effect %d step %d register %d: %02x, original %02x\n", tune, effect, n, k, ay[k], reg[k]);
            return 1;
        }
    }
    printf("tune %d effect %d: %d steps equal\n", tune, effect, n);
    return 0;
}
int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb"); int t, e, bad = 0;
    if (c < 2 || !f || fread(image, 1, 65536, f) != 65536) return 2;
    tune_data = image;
    for (t = 0; t < 28; t += 7) bad |= run(t, 0, -1, 3000);
    for (e = 0; e < 10; ++e) bad |= run(-1, e, 0, 400);
    bad |= run(14, 9, 100, 600);
    return bad;
}
