/* The picture: the ground on Layer 2, things on sprites, panel and texts on the tilemap. It reads
 * the state of the rules and never changes it. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

#define PLAY_WIDE 184
#define PLAY_HIGH 160
#define LAST_X    0xB7            /* of the play area */
#define LAST_Y    0x9F
#define ROWS_ALL  24
#define COLS_PLAY 23                /* columns of text beside the panel */

/* The parts of the bank, for view_do. */
#define VIEW_ON      0              /* once: tiles, palettes, layers */
#define VIEW_STAGE   1              /* the start of a stage */
#define VIEW_PASS    2              /* after each pass of the rules */
#define VIEW_FRAME   3              /* n: ticks since the pass. Waits for the frame, and shows it */
#define VIEW_FADE    4              /* n: 7 as painted, to 0 black: ground and things */
#define VIEW_OFF     5              /* texts only */
#define VIEW_TITLE   6              /* n: picture 0 to 3 of the title */
#define VIEW_PANEL   7              /* draws all of the panel */
#define VIEW_COUNTS  8              /* what changed in the panel */
#define VIEW_TEXT    9              /* n: address of the text. text_row, text_col, text_look */
#define VIEW_PAINT   10             /* n: colour 0 to 7 of a box of cells: box */
#define VIEW_CLEAR   11             /* the box is empty */
#define VIEW_BIG     12             /* n: address of a text of 16x16 letters */
#define VIEW_CRUMBLE 13             /* n: 7 to 1: the picture falls apart */
#define VIEW_ICONS   14             /* the kinds of machine of this stage, in the panel */
void view_do(uint8_t what, uint16_t n);

#define LOOK_SMALL 0
#define LOOK_TALL  1
extern uint8_t text_row, text_col, text_look, text_colour;
typedef struct {
    uint8_t row, col, wide, high;
} box_t;
extern box_t box;
extern char own_text[8];            /* the text at address 1 */
#define OWN_TEXT 1

/* What a test reads. In main memory, so that it is always there. */
extern volatile uint16_t passes, pictures, late_pictures, slots_short;
extern uint16_t camera;             /* 0 to 4095: the place in the map of the left edge */

#endif
