/* The pages in the window, and the original's printer. */
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "game/game.h"
#include "game/colours.h"
#include "show/show.h"

#define LEFT   72                       /* the window */
#define TOP    56
#define WIDTH  176
#define HEIGHT 128
#define MESSAGE_FIRST   128             /* group 8 of the panel's colours */
#define MESSAGE_COLOURS 9

static const uint8_t text_colours[8][4] = TEXT_COLOURS;
static uint8_t faded[512];
static uint8_t showing;                 /* SHOW_*: what the window has */
static uint8_t message_n;               /* tiles that messages use */

/* --- colours ---------------------------------------------------------------*/

/* Copies n colours of the palettes' page, darker by `dark` levels. */
static void dim(const uint8_t *p, uint8_t *q, uint16_t n, uint8_t dark)
{
    uint8_t r, g, b, a;

    for (; n; --n) {
        a = *p;
        ++p;
        r = a >> 5;
        g = (a >> 2) & 7;
        b = ((a & 3) << 1) | (*p & 1);
        ++p;
        r = r > dark ? r - dark : 0;
        g = g > dark ? g - dark : 0;
        b = b > dark ? b - dark : 0;
        *q = (r << 5) | (g << 2) | (b >> 1);
        ++q;
        *q = b & 1;
        ++q;
    }
}

/* The window at a brightness of 0 to 7: Layer 2, and the colours of messages. */
static void palette(uint8_t what, uint8_t light)
{
    uint8_t text[MESSAGE_COLOURS * 2];

    window(PAGE_PALETTES);
    dim(WINDOW + (what == SHOW_TITLE ? 512 : 0), faded, 256, 7 - light);
    dim(WINDOW + 512 + MESSAGE_FIRST * 2, text, MESSAGE_COLOURS, 7 - light);
    frame_wait();
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, 0, faded, 0);
    sp_pal_9bit_load(RPC_SELECT_TILEMAP_PALETTE_0, MESSAGE_FIRST, text, MESSAGE_COLOURS);
}

void *page_begin(uint8_t what)
{
    palette(what, 7);
    return 0;
}

/* 14 frames, as the original takes for its colours. */
void *page_fade(void)
{
    uint8_t light;

    for (light = 7; light; ) {
        --light;
        palette(showing, light);
        frame_wait();
    }
    view_stop();
    message_off();
    sp_l2_256_rect_fill(LEFT, TOP, WIDTH, HEIGHT, COL_BLACK);
    palette(SHOW_BLACK, 7);
    showing = SHOW_BLACK;
    return 0;
}

void *page_clear(uint8_t what)
{
    showing = what;
    if (what == SHOW_TITLE) {
        pic_t pic;
        uint8_t y;
        const uint8_t *from;
        uint16_t at;

        palette(SHOW_TITLE, 0);         /* the loading screen has other colours */
        pic_get(PIC_PANEL_SCREEN, &pic);
        for (y = TOP; y != TOP + HEIGHT; ++y) {
            at = ((uint16_t)(y & 31) << 8) + LEFT;
            window(pic.page + (y >> 5));
            from = WINDOW + at;
            memcpy(faded, from, WIDTH);
            window(SPO_PAGE_L2 + (y >> 5));
            memcpy(WINDOW + at, faded, WIDTH);
        }
        return 0;
    }
    view_stop();
    if (what == SHOW_BLACK) {
        sp_l2_256_rect_fill(LEFT, TOP, WIDTH, HEIGHT, COL_BLACK);
        return 0;
    }
    sp_l2_256_rect_fill(LEFT, TOP, WIDTH, HEIGHT, COL_PAGE);
    sp_l2_256_rect_fill(LEFT, TOP, WIDTH, 8, COL_EDGE);
    sp_l2_256_rect_fill(LEFT, TOP, 8, HEIGHT, COL_EDGE);
    return 0;
}

void *page_rule(uint8_t line)
{
    sp_l2_256_rect_fill(LEFT, line, WIDTH, 1, COL_RULE);
    return 0;
}

static void print8(uint8_t *to, uint8_t bits)
{
    uint8_t x;

    for (x = 8; x; --x, ++to, bits <<= 1)
        if (bits & 0x80)
            *to = COL_PRINT;
}

/* The title of the paper, and 8 squares of print. */
void *page_newspaper(void)
{
    pic_t pic;
    uint8_t y, n, row;
    uint16_t from;
    uint8_t *to;

    pic_get(PIC_PARTS_TITLE, &pic);
    for (y = 0; y != 19; ++y) {
        window(pic.page);
        memcpy(faded, WINDOW + pic.off + (uint16_t)y * 136, 136);
        row = y + 64;
        window(SPO_PAGE_L2 + (row >> 5));
        memcpy(WINDOW + ((uint16_t)(row & 31) << 8) + 88, faded, 136);
    }
    /* Two columns of print, each 8 characters wide. */
    for (y = 120; y != 184; ++y) {
        window(SPO_PAGE_L2 + (y >> 5));
        from = 0xC300 + (((y - 120) & 15) << 1);
        for (n = 0; n != 16; n += 2) {
            to = WINDOW + ((uint16_t)(y & 31) << 8) + (n < 8 ? 88 : 104) + (n << 3);
            print8(to, ORIG8(from));
            print8(to + 8, ORIG8(from + 1));
        }
    }
    return 0;
}

/* --- text ------------------------------------------------------------------*/

static uint8_t glyph[8];

static void get_glyph(uint8_t code, uint8_t big)
{
    uint8_t i;

    if (code < 32) {
        if (big)
            memset(glyph, 0xFF, 8);
        else
            for (i = 0; i != 8; ++i)
                glyph[i] = ORIG8(0xBB00 + ((uint16_t)code << 3) + i);
    } else {
        memcpy(glyph, rom_font + ((uint16_t)(code - 32) << 3), 8);
    }
}

static void on_page(uint8_t row, uint8_t col, uint8_t colour, uint8_t flags)
{
    uint8_t i, j, k, v, back, y = row << 3, lines = flags & BIG ? 16 : 8;
    const uint8_t *ink = text_colours[flags & BLACK_INK ? 0 : colour & 7];
    uint8_t *to;

    /* A character has a background of its own: it covers what is there. */
    back = colour >> 3 & 7;
    if (back && back != 7 && !(flags & BLACK_INK))
        back = text_colours[back][3];
    else if (showing != SHOW_PAGE)
        back = COL_BLACK;
    else
        back = row == 7 || col == 9 ? COL_EDGE : COL_PAGE;
    for (i = 0; i != lines; ++i, ++y) {
        k = flags & BIG ? i >> 1 : i;
        v = glyph[k];
        window(SPO_PAGE_L2 + (y >> 5));
        to = WINDOW + ((uint16_t)(y & 31) << 8) + (col << 3);
        k = ink[k < 3 ? 0 : k < 6 ? 1 : 2];
        for (j = 8; j; --j, ++to, v <<= 1)
            *to = v & 0x80 ? k : back;
    }
}

/* Colours of the original in group 8 of the panel's palette: 3 is clear there. */
static uint8_t map_colour(uint8_t c)
{
    c &= 7;
    return c == 3 ? 8 : c;
}

static void on_map(uint8_t row, uint8_t col, uint8_t colour, uint8_t flags)
{
    uint8_t ink = map_colour(colour), back = map_colour(colour >> 3);
    uint8_t half, i, j, v, halves = flags & BIG ? 2 : 1;
    uint16_t tile;
    uint8_t *to;

    for (half = 0; half != halves; ++half) {
        if (t_message + message_n >= TILES_MAX)
            return;
        tile = t_message + message_n;
        ++message_n;
        window(MAP_PAGE - 1 + (uint8_t)(tile >> 8));
        to = WINDOW + ((uint16_t)(uint8_t)tile << 5);
        for (i = 0; i != 8; ++i) {
            v = glyph[flags & BIG ? (half << 2) + (i >> 1) : i];
            for (j = 4; j; --j, ++to, v <<= 2)
                *to = (v & 0x80 ? ink : back) << 4 | (v & 0x40 ? ink : back);
        }
        cell(row + half, col, tile, 8);
    }
}

static void draw_char(uint8_t code, uint8_t row, uint8_t col, uint8_t colour, uint8_t flags)
{
    if (code == 0x20)
        return;
    get_glyph(code, flags & BIG);
    if (flags & ON_MAP)
        on_map(row, col, colour, flags);
    else
        on_page(row, col, colour, flags);
}

void *text_char(void)
{
    draw_char((uint8_t)text_at.text, text_at.row, text_at.col, text_at.colour, text_at.flags);
    return 0;
}

void *text_print(void)
{
    uint16_t p = text_at.text, loop = 0;
    uint8_t row = text_at.row, col = text_at.col, colour = text_at.colour, flags = text_at.flags;
    uint8_t v, n, w, h, c, turns = 0;

    for (;;) {
        v = ORIG8(p);
        ++p;
        if (v < 0x5B) {
            draw_char(v, row, col, colour, flags);
            ++col;
        } else if (v < 0x8C) {
            row += v - 0x73;
        } else if (v < 0xCD) {
            col += v - 0xAC;
        } else if (v < 0xE6) {
            c = ORIG8(p);
            ++p;
            for (n = v - 0xCD; n; --n, ++row)
                draw_char(c, row, col, colour, flags);
        } else if (v < 0xED) {
            colour = v - 0xA5;
        } else if (v < 0xF4) {
            colour = v - 0xEC;
        } else if (v == 0xFF) {
            text_at.row = row;
            text_at.col = col;
            return 0;
        } else if (v == 0xF4) {
            turns = ORIG8(p) - 1;
            ++p;
            loop = p;
        } else if (v == 0xF5) {
            if (turns) {
                --turns;
                p = loop;
            }
        } else if (v == 0xF6) {
            p += 2;
        } else if (v == 0xF7) {
            p = ORIG16(p);
        } else if (v == 0xF8) {
            colour = ORIG8(p);
            ++p;
        } else if (v == 0xF9) {
            w = ORIG8(p);
            h = ORIG8(p + 1);
            c = ORIG8(p + 2);
            p += 3;
            for (; h; --h, ++row)
                for (n = w; n; --n)
                    draw_char(c, row, col + n - 1, colour, flags);
        } else if (v == 0xFA) {
            n = ORIG8(p);
            c = ORIG8(p + 1);
            p += 2;
            for (; n; --n, ++col)
                draw_char(c, row, col, colour, flags);
        }
    }
}

void *message_off(void)
{
    uint8_t row, col;

    if (!message_n)
        return 0;
    for (row = 7; row != 23; ++row)
        for (col = 9; col != 31; ++col)
            cell(row, col, T_CLEAR, 0);
    message_n = 0;
    return 0;
}
