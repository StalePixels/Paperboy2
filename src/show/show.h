/* Bank show: the display. Only main.c calls these. */
#ifndef SHOW_H
#define SHOW_H

#include <stdint.h>

void *view_start(void);         /* the street, from the state of the rules */
void *view_pass(void);          /* moves everything to where the pass has it */
void *view_tile(void *at);      /* a tile of the map changed */
void view_stop(void);           /* no sprites, no scroll. In bank show only */

void *page_begin(uint8_t what);
void *page_fade(void);
void *page_clear(uint8_t what);
void *page_rule(uint8_t line);
void *page_newspaper(void);
void *text_print(void);         /* text_at */
void *text_char(void);          /* text_at */
void *message_off(void);

void *panel_score(void);
void *panel_lives(void);
void *panel_papers(void);
void *panel_pieces(void);       /* text_at.row and text_at.col */
void *panel_girl(void);

/* In bank show only. */
void cell(uint8_t row, uint8_t col, uint16_t tile, uint8_t group);

#endif
