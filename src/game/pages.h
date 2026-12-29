/* The RAM of the game, in 8K pages. src/spooge.h has those of the start-up.
 *
 *   10, 11     from 0x4000: the tilemap, then its tiles. The game reads no file once it plays
 *   18 to 23   Layer 2
 *   32 to 37   code banks rules, view, flow (banks.mk)
 *   48 to 51   the original from 0x4000 to 0xBFFF, as it runs
 *   52 to 63   its banks of the six stages, 16K each
 *   64 to 75   the tiles of the ground, two pages for each stage
 *   76 to 82   the tiles of the sprites, 64 in a page
 *   83 to 85   the pictures of the title
 *   86         our tables and palettes (data.h)
 *
 * The CPU sees: 0x0000 and 0x2000 pages of data, 0x4000 the tilemap, 0x8000 main memory, 0xC000 a
 * code bank. A function that changes the first two needs nothing of them before. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES  16
#define BANK_VIEW   17
#define BANK_FLOW   18

#define PAGE_L2     18
#define PAGE_ORIG   48
#define PAGE_STAGES 52
#define PAGE_GROUND 64
#define PAGE_TILES  76
#define PAGE_TITLE  83
#define PAGE_TABLES 86

#define PAGE_SOUND  (PAGE_ORIG + 3) /* 0xA000 to 0xBFFF */

#endif
