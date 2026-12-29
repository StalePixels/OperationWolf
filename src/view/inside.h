/* Between the files of the bank. */
#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>

/* text.c */
#define TILE_PANEL 0                /* 24 rows of 9 */
#define TILE_SMALL 216              /* from the space on */
#define TILE_TALL  275              /* two for each letter */
#define N_LETTERS  59
void letters_make(void);
void cell(uint8_t row, uint8_t col, uint16_t tile, uint8_t colour);
void cell_colour(uint8_t row, uint8_t col, uint8_t colour);
void text_print(uint16_t a);
void text_big(uint16_t a);
void box_paint(uint8_t colour);
void box_clear(void);
uint8_t *tile_at(uint16_t n);

/* panel.c */
void panel_make(void);
void panel_draw(void);
void panel_stage(void);
void panel_counts(void);

/* people.c */
void people_on(void);
void people_stage(void);
void people_pass(void);
void people_frame(uint8_t part);    /* part of a pass, in 64ths. Works out the sprites */
void people_send(void);             /* after the frame has begun */
void people_clear(void);

/* The tiles of sprites with nothing in them, a bit for each. The loader finds them. */
extern uint8_t empty_tiles[52];

#endif
