/* The panel on the tilemap. The tiles are those that setup.c made. */
#include <arch/zxn.h>

#include "mem/mem.h"
#include "game/game.h"
#include "show/show.h"

void cell(uint8_t row, uint8_t col, uint16_t tile, uint8_t group)
{
    uint8_t *p = WINDOW + CELL(row, col);

    window(MAP_PAGE);
    p[0] = (uint8_t)tile;
    p[1] = group << 4 | (uint8_t)(tile >> 8);
}

/* n digits and the 0 that is always at the end. */
static void number(uint8_t row, uint8_t col, uint16_t value, uint8_t n, uint8_t red)
{
    static const uint16_t tens[] = { 1, 10, 100, 1000, 10000 };
    uint8_t d;

    for (; n; --n, ++col) {
        for (d = 0; value >= tens[n - 1]; ++d)
            value -= tens[n - 1];
        cell(row, col, T_DIGITS + (red ? 10 : 0) + (d > 9 ? 9 : d), 2);
    }
    cell(row, col, T_DIGITS + (red ? 10 : 0), 2);
}

void *panel_score(void)
{
    number(2, 1, score, 5, 0);
    number(3, 2, damage, 4, 1);
    return 0;
}

void *panel_lives(void)
{
    uint8_t i;

    for (i = 0; i != 6; ++i)
        cell(5, i + 1, i < lives ? t_heart : T_BLACK, i < lives ? 2 : 0);
    return 0;
}

/* Piece n of the original, 1 to 8, at a character position. */
static void piece(uint8_t n, uint8_t row, uint8_t col)
{
    uint8_t i, at = (n - 1) << 2;

    for (i = 0; i != 4; ++i)
        cell(row + (i >> 1), col + (i & 1), T_PIECES + at + i, piece_group[at + i]);
}

void *panel_papers(void)
{
    uint8_t row, col, n = 0;

    for (row = 15; row != 23; row += 2)
        for (col = 1; col != 7; col += 2, ++n)
            piece(n < papers ? 7 : 8, row, col);
    return 0;
}

void *panel_pieces(void)
{
    piece(text_at.row, 9, 1);
    piece(text_at.col, 9, 3);
    return 0;
}

void *panel_girl(void)
{
    uint8_t i;

    for (i = 0; i != 36; ++i)
        cell(7 + i / 6, 1 + i % 6, T_PIECES + 32 + i, piece_group[32 + i]);
    return 0;
}
