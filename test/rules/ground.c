/* Runs the original's own drawing of the ground: ground MEMORY PHASE MAP BANK ROWS
 * MEMORY is 64K as it is at 0x9DBB of a stage. Writes the play area, 23 bytes by 160 lines. */
#include <stdio.h>
#include <stdlib.h>
#include "z80.h"
static u8 port_in(u16 p) { (void)p; return 255; }
static u8 read_r(void) { return 0; }
int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb"); int y, x; long n = 0; u16 a; int phase = atoi(v[2]);
    static const u16 at[8] = { 0xE1B9, 0xE39C, 0, 0xE15B, 0xE279, 0, 0xE14F, 0xE103 };
    if (c < 5 || !f || fread(M, 1, 65536, f) != 65536) return 2;
    for (y = 0; y < 7; ++y) if (y < atoi(v[5])) M[at[atoi(v[4])] + 9 * y + y] = atoi(v[3]);
    M[0x9DBF] = phase - 1;
    if (!phase) return 3;
    Z.sp = 0xB3AE; Z.pc = 0x9DBB;
    while (Z.pc != 0x5D6C && ++n < 1000000) step1();
    for (y = 0; y < 160; ++y) { { int l = y + 32; a = 0x8000 | (l & 0xC0) << 5 | (l & 7) << 8 | (l & 0x38) << 2 | 6; } for (x = 0; x < 23; ++x) putchar(M[a + x]); }
    return n >= 1000000;
}
