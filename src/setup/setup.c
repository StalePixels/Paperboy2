/* What is made once from the finished pictures: patterns, mirrored tiles, and
 * the tiles of the panel. Page setup: sp_far8(setup_run, PAGE_SETUP). */
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "layer2/layer2.h"
#include "sprite/sprite.h"
#include "tilemap/tilemap.h"
#include "game/game.h"
#include "sound/effects.h"

static uint8_t row_of[256], tile_of[64];
static uint16_t tiles_n;

/* A sprite of 24x24 as four 4-bit patterns of 16x16, clear at the right and below. */
static void pattern(uint8_t n, uint8_t page, uint16_t from)
{
    uint8_t x, y, a, b, group = 0;
    uint16_t to = (uint16_t)(n & 15) << 9, at;

    for (y = 0; y != 32; ++y) {
        memset(row_of, PIC_TRANSPARENT, 32);
        if (y < 24) {
            window(page);
            memcpy(row_of, WINDOW + from, 24);
            from += 24;
        }
        window(PAGE_PATTERNS + (n >> 4));
        for (x = 0; x != 32; x += 2) {
            a = row_of[x];
            b = row_of[x + 1];
            if (a != PIC_TRANSPARENT)
                group = a >> 4;
            else if (b != PIC_TRANSPARENT)
                group = b >> 4;
            at = to + ((uint16_t)(y & 16) << 4) + ((uint16_t)(x & 16) << 3) + ((y & 15) << 3) + ((x & 15) >> 1);
            WINDOW[at] = a << 4 | (b & 15);
        }
    }
    sprite_group[n] = group;
}

static void patterns(void)
{
    static const uint16_t sheets[] = { PIC_SPRITES_0, PIC_SPRITES_1, PIC_SPRITES_2, PIC_SPRITES_3, PIC_GIRL_RIDE };
    pic_t pic;
    uint8_t n = 0, s;
    uint16_t at, end;

    for (s = 0; s != 5; ++s) {
        pic_get(sheets[s], &pic);
        end = pic.off + pic.h * 24;
        for (at = pic.off; at != end; at += 576, ++n)
            pattern(n, pic.page, at);
    }
}

/* Copies `row_of` turned from left to right in rows of 16. */
static void mirror(const uint8_t *from, uint8_t *to)
{
    uint8_t x, n;

    for (n = 16; n; --n, from += 16)
        for (x = 16; x; ++to) {
            --x;
            *to = from[x];
        }
}

static void mirrored(void)
{
    uint8_t page, n;

    for (page = 0; page != 8; ++page)
        for (n = 0; n != 32; ++n) {
            window(GRP_TILES_PAGE + page);
            memcpy(row_of, WINDOW + ((uint16_t)n << 8), 256);
            window(PAGE_MIRRORED + page);
            mirror(row_of, WINDOW + ((uint16_t)n << 8));
        }
}

/* --- tiles of the panel ----------------------------------------------------*/

/* tile_of has 64 indexes. Writes the tile and returns the group of its colours. */
static uint8_t tile_put(uint16_t tile)
{
    uint8_t *to = WINDOW + ((uint16_t)(uint8_t)tile << 5);
    const uint8_t *p = tile_of;
    uint8_t n;

    window(MAP_PAGE - 1 + (uint8_t)(tile >> 8));
    for (n = 32; n; --n, p += 2, ++to)
        *to = p[0] << 4 | (p[1] & 15);
    return tile_of[0] >> 4;
}

/* Reads 8x8 pixels of a picture. */
static void tile_get(const pic_t *pic, uint8_t col, uint16_t row)
{
    uint16_t at = pic->off + (row << 3) * pic->w + (col << 3);
    uint8_t y, page;

    for (y = 0; y != 64; y += 8, at += pic->w) {
        page = pic->page + (uint8_t)(at >> 13);
        window(page);
        memcpy(tile_of + y, WINDOW + (at & 0x1FFF), 8);
    }
}

static void digits(void)
{
    /* the white and the red of group 2, from the top */
    static const uint8_t white[8] = { 0x2E, 0x2E, 0x2E, 0x2D, 0x2D, 0x2C, 0x2C, 0x2B };
    static const uint8_t red[8] = { 0x2A, 0x2A, 0x29, 0x29, 0x29, 0x28, 0x28, 0x27 };
    uint8_t n, y, x, v;
    const uint8_t *g;

    for (n = 0; n != 20; ++n) {
        g = rom_font + ((uint16_t)(16 + n % 10) << 3);
        for (y = 0; y != 8; ++y)
            for (v = g[y], x = 0; x != 8; ++x, v <<= 1)
                tile_of[(y << 3) + x] = v & 0x80 ? (n < 10 ? white : red)[y] : 0x20;
        tile_put(T_DIGITS + n);
    }
}

static void panel(void)
{
    pic_t pic;
    uint8_t row, col, group, half[32], i;
    uint16_t tile;
    uint8_t *p;

    window(MAP_PAGE);
    p = WINDOW + MAP_OFFSET;
    for (tile = 1280; tile; --tile, p += 2) {
        p[0] = T_BLACK;
        p[1] = 0;
    }
    tiles_n = T_PANEL;
    pic_get(PIC_PANEL_SCREEN, &pic);
    for (row = 0; row != 24; ++row)
        for (col = 0; col != 32; ++col) {
            if (row >= 7 && row < 23 && col >= 9 && col < 31) {
                tile = T_CLEAR;
                group = 0;
            } else {
                /* a page has 32 lines, so 4 rows */
                window(pic.page + (row >> 2));
                for (i = 0; i != 8; ++i)
                    memcpy(tile_of + (i << 3), WINDOW + ((uint16_t)((row & 3) * 8 + i) << 8) + (col << 3), 8);
                group = tile_put(tiles_n);
                p = WINDOW + ((uint16_t)(uint8_t)tiles_n << 5);
                memcpy(half, p, 32);
                for (tile = T_PANEL; tile != tiles_n; ++tile) {
                    window(MAP_PAGE - 1 + (uint8_t)(tile >> 8));
                    p = WINDOW + ((uint16_t)(uint8_t)tile << 5);
                    if (!memcmp(p, half, 32))
                        break;
                }
                if (tile == tiles_n)
                    ++tiles_n;
            }
            if (row == 5 && col == 1)
                t_heart = tile;
            window(MAP_PAGE);
            p = WINDOW + CELL(row, col);
            p[0] = (uint8_t)tile;
            p[1] = group << 4 | (uint8_t)(tile >> 8);
        }
    t_message = tiles_n;
}

static void pieces(void)
{
    pic_t pic;
    uint8_t n;

    pic_get(PIC_PARTS_PIECES, &pic);
    for (n = 0; n != 32; ++n) {
        tile_get(&pic, n & 1, 2 + (n >> 1));
        piece_group[n] = tile_put(T_PIECES + n);
    }
    pic_get(PIC_GIRL_FACE, &pic);
    for (n = 0; n != 36; ++n) {
        tile_get(&pic, n % 6, n / 6);
        piece_group[32 + n] = tile_put(T_PIECES + 32 + n);
    }
}

void *setup_run(void)
{
    patterns();
    mirrored();

    memset(tile_of, 0x03, 64);
    tile_put(T_CLEAR);
    memset(tile_of, 0x00, 64);
    tile_put(T_BLACK);
    digits();
    pieces();
    panel();
    effects_make();

    /* The panel is over the sprites, and those are over Layer 2, which shows
     * only in the window. Bit 6: sprite 0 is on top. */
    sp_l2_256_clip_set(72, 247, 56, 183);
    sp_spr_clip_set(72, 247, 56, 183);
    sp_spr_hide_all(0, 0);
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_tmap_transparency_set(3);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    sp_tmap_clip_set(0, 159, 0, 255);
    ZXN_NEXTREG(0x6E, 0x36);            /* the map at 0x7600 */
    ZXN_NEXTREG(0x6F, 0x00);            /* the tiles at 0x4000 */
    ZXN_NEXTREG(0x6B, 0x83);            /* on, 40 columns, 512 tiles, over the ULA */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_USL | 0x40);
    return 0;
}
