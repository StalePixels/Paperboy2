/* The plan of the memory, and what the banks share. AGENTS.md explains it. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- pages of 8K -----------------------------------------------------------
 *
 *   10, 11   tiles and map of the tilemap
 *   18 to 23 Layer 2
 *   31       code page setup: runs once
 *   32, 33   code bank play: rules and flow
 *   34, 35   code bank show: the display
 *   48 to 52 the original at 0x6000 to 0xFFFF
 *   53       the original's panel
 *   54 to 68 finished pictures: tiles, sprites, parts
 *   69 to 74 the finished panel
 *   75 to 78 sprites as 4-bit patterns, 512 bytes each
 *   79 to 86 the tiles, mirrored
 *   87       palettes
 *   88 to 92 sound samples
 */
#define BANK_PLAY      16
#define BANK_SHOW      17
#define PAGE_SETUP     31
#define PAGE_ORIG_A000 50
#define PAGE_ORIG_C000 51
#define PAGE_ORIG_E000 52
#define PAGE_PATTERNS  75
#define PAGE_MIRRORED  79
#define PAGE_PALETTES  87
#define PAGE_SAMPLES   88

#define GRP_TILES_PAGE 54               /* tiles/0, and one page for each of the 8 */

/* MMU3 is the window for everything that is not always mapped. */
#define WINDOW ((uint8_t *)0x6000)
void window(uint8_t page) __z88dk_fastcall;

/* The texts of the results are at 0x9C60 to 0x9CE7 in the original, below what
 * ORIG8 reads. main.c copies them to 0xA800, where the original built its map. */
#define PAGE_ORIG_8000 49
#define LOW_TEXTS      0x9C60
#define LOW_TEXTS_LEN  0x88
#define LOW_TEXT(a)    (0xA800 + (a) - LOW_TEXTS)

/* --- the tilemap: 4-bit tiles, colour 3 of a group clear -------------------*/
#define MAP_PAGE     11
#define MAP_OFFSET   0x1600             /* 0x7600 in bank 5 */
#define CELL(row, col) (MAP_OFFSET + ((((uint16_t)(row) + 4) * 40 + (col) + 4) << 1))
#define TILES_MAX    432
enum { T_CLEAR, T_BLACK, T_DIGITS, T_PIECES = T_DIGITS + 20, T_PANEL = T_PIECES + 32 + 36 };
extern uint16_t t_message;              /* the first tile that messages can use */
extern uint8_t piece_group[8 * 4 + 36]; /* the colours of T_PIECES and after */
extern uint16_t t_heart;

#define SPRITES 63                      /* 53 and up: the girl in the place of 0 to 9 */
extern uint8_t sprite_group[SPRITES];
extern uint8_t girl, car_colour;
extern uint8_t rom_font[768];

/* --- time ------------------------------------------------------------------
 *
 * The clock counts in 1/300 of a second: 6 a frame at 50 Hz, 5 at 60 Hz. */
#define PASS 18                         /* a pass of the original: 3/50 s */
extern volatile uint16_t clock;
extern uint8_t frame_units;
void frame_wait(void);
void wait_ms20(uint8_t n) __z88dk_fastcall;     /* n/50 of a second */

/* --- sound -----------------------------------------------------------------*/
typedef struct { uint8_t page; uint16_t off, len; } sample_t;
extern sample_t samples[SOUNDS];
void sound_quiet(void);

/* --- the display, from any bank --------------------------------------------*/
enum { SHOW_TITLE, SHOW_BLACK, SHOW_PAGE, SHOW_STREET };
#define BIG       1                     /* letters of two rows */
#define BLACK_INK 2                     /* whatever the text says */
#define ON_MAP    4                     /* on the tilemap, over the street */
void s_begin(uint8_t what) __z88dk_fastcall;    /* fades in what was drawn */
void s_fade(void);                      /* the window goes black */
void s_clear(uint8_t what) __z88dk_fastcall;
typedef struct { uint16_t text; uint8_t row, col, colour, flags; } text_t;
extern text_t text_at;
void s_text(uint16_t text, uint8_t row, uint8_t col, uint8_t colour, uint8_t flags);
void s_char(uint8_t code, uint8_t row, uint8_t col, uint8_t colour, uint8_t flags);
void s_rule(uint8_t line) __z88dk_fastcall;
void s_newspaper(void);
void s_message_off(void);
void s_score(void);
void s_pieces(uint8_t left, uint8_t right);
void s_girl(void);
void s_street(void);                    /* the street from the map, from here on */

void *play_run(void);                   /* bank play */
void *setup_run(void);                  /* page setup */

#endif
