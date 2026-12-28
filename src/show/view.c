/* The street on Layer 2, and the sprites.
 *
 * Layer 2 holds 16 by 12 tiles of the map and scrolls. A tile (row, column) of
 * the map is always at the same place in it, so a pass draws only the tiles
 * that come into view. Between two passes everything moves in even steps.
 */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "layer2/layer2.h"
#include "sprite/sprite.h"
#include "game/game.h"
#include "show/show.h"

#define WINDOW_X 72
#define WINDOW_Y 56
#define L2_COLS  16
#define L2_ROWS  12

/* What is drawn: the row of the map plus 1, or 0, and the column. */
static uint8_t drawn_row[L2_ROWS * L2_COLS], drawn_col[L2_ROWS * L2_COLS];

/* 32 places for a sprite of four patterns. */
#define PLACES 32
static uint8_t place_of[SPRITES], in_place[PLACES], used[PLACES], pass_n;

typedef struct { uint8_t on; int16_t x, y; } was_t;
static was_t was[THINGS + 1];
static uint8_t old_px, old_py, started;
static uint16_t pass_end;

static uint8_t attributes[(THINGS + 1) * 4 * 5];
static uint8_t sprites_n, sprites_were;
static uint8_t scroll_x, scroll_y;

static void draw_tile(uint8_t row, uint8_t col)
{
    uint8_t v = row < MAP_H ? map[((uint16_t)row << 5) | col] : 0;

    window((leg == LEG_BACK ? PAGE_MIRRORED : GRP_TILES_PAGE) + (v >> 5));
    sp_l2_256_blit16(col << 4, (row % L2_ROWS) << 4, WINDOW + ((uint16_t)(v & 31) << 8));
}

/* Draws what is missing of rows by cols tiles, from the place (x, y) in units of 8. */
static void fill(uint8_t x, uint8_t y, uint8_t rows, uint8_t cols)
{
    uint8_t r = y >> 1, c, i, m, k;

    for (; rows; --rows, ++r) {
        c = x >> 1;
        k = (r % L2_ROWS) << 4;
        for (m = cols; m; --m, ++c) {
            c &= 31;
            i = k | (c & 15);
            if (drawn_row[i] != r + 1 || drawn_col[i] != c) {
                drawn_row[i] = r + 1;
                drawn_col[i] = c;
                draw_tile(r, c);
            }
        }
    }
}

void *view_tile(void *at)
{
    uint8_t row = (uint16_t)at >> 5, col = (uint8_t)(uint16_t)at & 31;
    uint8_t i = ((row % L2_ROWS) << 4) | (col & 15);

    if (drawn_row[i] == row + 1 && drawn_col[i] == col)
        draw_tile(row, col);
    return 0;
}

/* The place of a sprite in pattern memory. It uploads the sprite when it is
 * not there, over one that neither this pass nor the last one shows. */
static uint8_t place(uint8_t sprite)
{
    uint8_t p = place_of[sprite], i;

    if (p == 0xFF) {
        for (p = 0, i = 0; i != PLACES; ++i) {
            if (in_place[i] == 0xFF) {
                p = i;
                break;
            }
            if ((uint8_t)(pass_n - used[i]) > (uint8_t)(pass_n - used[p]))
                p = i;
        }
        if (in_place[p] != 0xFF)
            place_of[in_place[p]] = 0xFF;
        in_place[p] = sprite;
        place_of[sprite] = p;
        window(PAGE_PATTERNS + (sprite >> 4));
        sp_spr_4bpp_pattern_upload(p << 2, 4, WINDOW + ((uint16_t)(sprite & 15) << 9));
    }
    used[p] = pass_n;
    return p;
}

static uint8_t *put;

static void quarter(int16_t x, int16_t y, uint8_t pattern, uint8_t flags)
{
    uint8_t *a = put;

    a[0] = (uint8_t)x;
    a[1] = (uint8_t)y;
    a[2] = flags | ((uint8_t)((uint16_t)x >> 8) & 1);
    a[3] = 0xC0 | pattern >> 1;
    a[4] = 0x80 | (pattern & 1 ? 0x40 : 0) | ((uint8_t)((uint16_t)y >> 8) & 1);
    put = a + 5;
}

static uint8_t picture_of(const shown_t *s)
{
    return girl && s->sprite < 10 ? s->sprite + 53 : s->sprite;
}

/* The attributes of all sprites, `part` of 256 on the way from the last pass. */
static void place_all(uint16_t part)
{
    const shown_t *s = shown + shown_n;
    uint8_t n, v, p, flags;
    int16_t x, y;
    was_t *w;

    put = attributes;
    for (n = shown_n; n; --n) {
        --s;
        w = was + s->n;
        x = (int16_t)s->col << 3;
        y = s->line;
        if (w->on) {
            x = w->x + (int16_t)((x - w->x) * (int16_t)part >> 8);
            y = w->y + (int16_t)((y - w->y) * (int16_t)part >> 8);
        }
        x += 32 + WINDOW_X;
        y += 32 + WINDOW_Y;
        v = picture_of(s);
        p = place_of[v] << 2;
        flags = (v >= 0x22 && v < 0x28 ? 3 + car_colour : sprite_group[v]) << 4;
        if (s->mirror) {
            flags |= SP_SPR_XMIRROR;
            quarter(x + 8, y, p, flags);
            quarter(x - 8, y, p + 1, flags);
            quarter(x + 8, y + 16, p + 2, flags);
            quarter(x - 8, y + 16, p + 3, flags);
        } else {
            quarter(x, y, p, flags);
            quarter(x + 16, y, p + 1, flags);
            quarter(x, y + 16, p + 2, flags);
            quarter(x + 16, y + 16, p + 3, flags);
        }
    }
    sprites_n = shown_n << 2;
}

/* Sends attributes and scroll. Call it straight after the frame starts. */
static void send(void)
{
    const uint8_t *a = attributes;
    uint8_t n;

    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, scroll_x);
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, scroll_y);
    z80_outp(__IO_SPRITE_SLOT, 0);
    for (n = sprites_n; n; --n) {
        z80_otir((void *)a, __IO_SPRITE_ATTRIBUTE, 5);
        a += 5;
    }
    for (n = sprites_n; n < sprites_were; ++n) {
        z80_outp(__IO_SPRITE_ATTRIBUTE, 0);
        z80_outp(__IO_SPRITE_ATTRIBUTE, 0);
        z80_outp(__IO_SPRITE_ATTRIBUTE, 0);
        z80_outp(__IO_SPRITE_ATTRIBUTE, 0x40);
        z80_outp(__IO_SPRITE_ATTRIBUTE, 0);
    }
    sprites_were = sprites_n;
}

static void scroll_to(uint16_t part)
{
    int8_t dx = (int8_t)(((px - old_px + 32) & 63) - 32);
    int8_t dy = (int8_t)(py - old_py);
    uint16_t x = ((uint16_t)old_px << 3) + (int16_t)((int16_t)(dx << 3) * (int16_t)part >> 8);
    uint16_t y = ((uint16_t)old_py << 3) + (int16_t)((int16_t)(dy << 3) * (int16_t)part >> 8);

    scroll_x = (uint8_t)x - WINDOW_X;
    scroll_y = (y + 192 - WINDOW_Y) % 192;
}

/* Every sprite of the pass gets its patterns. */
static void patterns(void)
{
    const shown_t *s = shown;
    uint8_t n;

    ++pass_n;
    for (n = shown_n; n; --n, ++s)
        place(picture_of(s));
}

static void remember(void)
{
    const shown_t *s = shown;
    uint8_t n;

    for (n = 0; n != THINGS + 1; ++n)
        was[n].on = 0;
    for (n = shown_n; n; --n, ++s) {
        was[s->n].on = 1;
        was[s->n].x = (int16_t)s->col << 3;
        was[s->n].y = s->line;
    }
    old_px = px;
    old_py = py;
}

void *view_start(void)
{
    memset(drawn_row, 0, sizeof drawn_row);
    memset(was, 0, sizeof was);
    memset(place_of, 0xFF, sizeof place_of);
    memset(in_place, 0xFF, sizeof in_place);
    old_px = px;
    old_py = py;
    shown_n = 0;
    fill(px & 63, py, 9, 12);
    scroll_to(0);
    place_all(256);
    frame_wait();
    send();
    started = 0;
    return 0;
}

void view_stop(void)
{
    sprites_n = 0;
    scroll_x = scroll_y = 0;
    frame_wait();
    send();
}

void *view_pass(void)
{
    const shown_t *s = shown;
    uint16_t part;
    uint8_t n, t, ahead = 0;
    int16_t d;

    if (!started) {
        started = 1;
        pass_end = clock;
    }
    if ((int16_t)(clock - pass_end) > 2 * PASS)
        pass_end = clock;
    fill(px & 63, py, 9, 12);
    patterns();
    /* What was not there, or jumps, does not glide. */
    for (n = shown_n; n; --n, ++s) {
        d = was[s->n].x - ((int16_t)s->col << 3);
        if (d > 64 || d < -64)
            was[s->n].on = 0;
    }
    do {
        t = (uint8_t)(clock + frame_units - pass_end);
        if (t >= PASS)
            part = 256;
        else
            part = (uint16_t)t * 455 >> 5;
        scroll_to(part);
        place_all(part);
        frame_wait();
        send();
        /* The first frame of a pass has the rules and the patterns to do. So
         * the second one draws what the next move, by 1 at most, can bring. */
        if (!ahead && py) {
            fill((px - 1) & 63, py - 1, 10, 13);
            ahead = 1;
        }
    } while ((int16_t)(clock - pass_end) < PASS);
    pass_end += PASS;
    remember();
    return 0;
}
