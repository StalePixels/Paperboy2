/* The order of the game: menu, newspaper, streets, course, results. */
#include <stdint.h>
#include <string.h>
#include <z80.h>

#include "game/game.h"
#include "play/tune.h"

/* What a key line says: port high byte, then the bit. In the order in which
 * the original asks for them. */
enum { K_LEFT, K_RIGHT, K_FAST, K_SLOW, K_THROW, K_PAUSE, KEYS };
typedef struct { uint8_t line, bit; } key_t;
static key_t keys[KEYS] = {
    { 0xDF, 0x02 }, { 0xDF, 0x01 }, { 0xFB, 0x01 }, { 0xFD, 0x01 }, { 0x7F, 0x01 }, { 0xBF, 0x10 }
};
static const key_t sinclair[5] = {
    { 0xEF, 0x10 }, { 0xEF, 0x08 }, { 0xEF, 0x02 }, { 0xEF, 0x04 }, { 0xEF, 0x01 }
};
enum { KEMPSTON, SINCLAIR, KEYBOARD };
static uint8_t control;

static uint16_t eyes;

static uint8_t line(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE) & 31;
}

static uint8_t down(const key_t *k)
{
    return line(k->line) & k->bit;
}

static uint8_t any_key(void)
{
    return line(0);
}

static void wait_release(void)
{
    while (any_key())
        ;
}

static void wait_key(void)
{
    wait_release();
    while (!any_key())
        rnd();
}

static void read_keys(void)
{
    const key_t *k = control == SINCLAIR ? sinclair : keys;
    uint8_t v, i;

    in_keys = 0;
    if (control == KEMPSTON) {
        v = z80_inp(0x1F);
        if (v & 2)
            in_keys |= KEY_LEFT;
        if (v & 1)
            in_keys |= KEY_RIGHT;
        if (v & 8)
            in_keys |= KEY_FAST;
        if (v & 4)
            in_keys |= KEY_SLOW;
        if (v & 16)
            in_keys |= KEY_THROW;
        return;
    }
    for (i = 0; i != 5; ++i, ++k)
        if (down(k))
            in_keys |= 1 << i;
}

/* --- menus -----------------------------------------------------------------*/

static void title(void)
{
    s_clear(SHOW_TITLE);
    s_begin(SHOW_TITLE);
    wait_release();
    tune_begin();
    while (!any_key()) {
        frame_wait();
        if (!tune_frame())
            break;
    }
    tune_end();
    s_fade();
}

static void boy_or_girl(void)
{
    uint8_t v;

    s_text(0xEE83, 10, 11, 0x47, BIG);
    wait_release();
    for (;;) {
        v = line(0xF7);
        if (v & 2)
            break;
        if (v & 1) {
            girl = 1;
            s_girl();
            break;
        }
    }
    s_clear(SHOW_BLACK);
}

/* The rows of the keyboard, with the original's letters: codes below 4 have a name. */
static uint8_t key_down(key_t *k)
{
    uint16_t p = 0xEA57;
    uint8_t v, n, bit;

    for (n = 8; n; --n, p += 6) {
        v = line(ORIG8(p));
        if (!v)
            continue;
        for (bit = 1; !(v & bit); bit <<= 1)
            ++p;
        k->line = ORIG8(p - (bit == 1 ? 0 : bit == 2 ? 1 : bit == 4 ? 2 : bit == 8 ? 3 : 4));
        k->bit = bit;
        return ORIG8(p + 1);
    }
    return 0xFE;
}

static void redefine(void)
{
    uint8_t used[KEYS], n, i, code;
    uint16_t name;
    key_t k;

    s_clear(SHOW_BLACK);
    wait_release();
    s_text(0xBCFA, 9, 13, 0x47, 0);
    for (n = 0; n != KEYS; ) {
        code = key_down(&k);
        for (i = 0; i != n && used[i] != code; ++i)
            ;
        if (code == 0xFE || i != n)
            continue;
        used[n] = code;
        keys[n] = k;
        if (code < 4) {
            name = 0xEA2A;
            for (i = code; i; --i) {
                while (ORIG8(name) != 0xFF)
                    ++name;
                ++name;
            }
            s_text(name, 11 + n + n, 24, 0x46, 0);
        } else {
            s_char(code, 11 + n + n, 24, 0x46, 0);
        }
        v_sound(SND_TICK);
        ++n;
    }
    wait_key();
    s_clear(SHOW_BLACK);
}

static void menu(void)
{
    uint8_t v;

    for (;;) {
        s_clear(SHOW_BLACK);
        s_text(0xBD46, 8, 9, 0x47, 0);
        wait_release();
        for (;;) {
            rnd();
            v = line(0xF7);
            if (v & 4)
                control = KEYBOARD;
            else if (v & 2)
                control = SINCLAIR;
            else if (v & 1)
                control = KEMPSTON;
            else if (v & 8)
                break;
            else
                continue;
            return;
        }
        redefine();
    }
}

/* --- pages -----------------------------------------------------------------*/

static void newspaper(void)
{
    uint8_t n = rnd() & 14;
    uint16_t table = 0xBEF6;

    if (headline) {
        n = headline << 1;
        table = 0xBF06;
        headline = 0;
    }
    s_clear(SHOW_PAGE);
    s_newspaper();
    s_rule(88);
    s_rule(89);
    s_rule(116);
    s_text(ORIG16(table + n), 12, 9, 0, BIG | BLACK_INK);
    s_begin(SHOW_PAGE);
    wait_key();
}

static void street_name(void)
{
    s_clear(SHOW_PAGE);
    s_text(ORIG16(0xB9D3 + street + street), 8, 9, 0, BIG | BLACK_INK);
    s_rule(84);
    s_rule(85);
    s_text(ORIG16(0xBCE6 + day + day), 10, 15, 0, BLACK_INK);
}

/* The houses, those of the subscribers and the others. The texts move the place. */
static void houses(void)
{
    uint8_t back = leg == LEG_BACK, i, row = 13, col = back ? 25 : 14;
    uint16_t text;

    street_name();
    s_text(back ? 0xBC7B : 0xBC2E, 21, back ? 17 : 12, 0, BLACK_INK);
    s_text(back ? 0xBC64 : 0xBC59, 13, back ? 27 : 10, 0, BLACK_INK);
    for (i = 0; i != boxes_n[back]; ++i) {
        text = back ? (boxes[1][i].other ? 0xBC75 : 0xBC6F) : (boxes[0][i].other ? 0xBC53 : 0xBC4D);
        s_text(text, row, col, 0, BLACK_INK);
        row = text_at.row;
        col = text_at.col;
    }
    rules_leg_boxes();
    s_begin(SHOW_PAGE);
    wait_key();
    s_fade();
}

/* --- the street ------------------------------------------------------------*/

static void add_score(void)
{
    if (!score_add && !damage_add)
        return;
    score += score_add;
    damage += damage_add;
    score_add = damage_add = 0;
    s_score();
}

/* The portrait blows bubbles. */
static void face(void)
{
    if (girl || counter & 3)
        return;
    if (!ORIG8(eyes)) {
        if (last_random < 10)
            eyes = 0xA75A;
        return;
    }
    s_pieces(ORIG8(eyes), ORIG8(eyes + 1));
    eyes += 2;
}

static void cheats(void)
{
    if (!(line(0xFE) & 1 && line(0xF7) & 1 && line(0xEF) & 1 && line(0xFD) & 16))
        return;
    cheat = !cheat;
    s_text(cheat ? 0xC7C6 : 0xC7D9, 9, 12, 0x47, BIG | ON_MAP);
    wait_ms20(79);
    wait_release();
    s_message_off();
}

static uint8_t aborted(void)
{
    uint16_t p = 0xC7B7;
    uint8_t col = 13;

    if (down(keys + K_PAUSE))
        wait_key();
    if (!(line(0x7F) & 1 && line(0xFE) & 1))
        return 0;
    for (; ORIG8(p) != 0xFF; ++p, ++col) {
        s_char(0, 13, col, 0x7F, BIG | ON_MAP);
        v_sound(SND_RING);
        wait_ms20(1);
        s_char(ORIG8(p), 13, col, 0x4F, BIG | ON_MAP);
    }
    wait_ms20(79);
    return 1;
}

static uint8_t banner;

static void course_banner(void)
{
    uint8_t want = !course ? 0 : py >= 0xDC ? 1 : py < 10 ? 2 : 0;

    if (want == banner)
        return;
    banner = want;
    s_message_off();
    if (want)
        s_text(want == 1 ? 0xB9EB : 0xB9DB, 9, 13, 0x47, BIG | ON_MAP);
}

static uint8_t ride_leg(void)
{
    uint8_t r;

    rules_leg_start();
    if (!course)
        houses();
    banner = 0;
    s_street();
    s_begin(SHOW_STREET);
    do {
        read_keys();
        r = rules_pass();
        add_score();
        if (r)
            break;
        course_banner();
        face();
        cheats();
        if (aborted())
            r = RUN_ABORT;
    } while (!r);
    add_score();
    s_fade();
    return r;
}

/* --- the end of a day ------------------------------------------------------*/

static void bonus(void)
{
    street_name();
    s_text(0xDAFC, 14, 9, 0x40, BIG);
    s_begin(SHOW_PAGE);
    wait_ms20(24);
    while (damage) {
        --damage;
        if (score) {
            --score;
            v_sound(SND_RING);
            wait_ms20(1);
        }
        s_score();
    }
}

/* 0: he is fired. */
static uint8_t results(void)
{
    uint8_t n, col;

    street_name();
    if (!delivered) {
        s_text(LOW_TEXT(0x9C60), 12, 11, 0x40, BIG);
        s_begin(SHOW_PAGE);
        wait_ms20(24);
        s_text(LOW_TEXT(0x9C91), 21, 14, 0x40, 0);
        wait_ms20(79);
        return 0;
    }
    if (!lost) {
        s_text(LOW_TEXT(0x9CA1), 13, 14, 0x40, BIG);
        s_begin(SHOW_PAGE);
        wait_ms20(24);
        s_text(LOW_TEXT(0x9CDC), 20, 15, 0x40, 0);
        rules_clear_run();
    } else {
        s_text(LOW_TEXT(0x9CC6), 13, 10, 0x40, BIG);
        s_begin(SHOW_PAGE);
        for (n = lost, col = 12; n; --n, col += 2) {
            s_char(0x12, 16, col, 0x79, 0);
            v_sound(SND_RING);
            wait_ms20(12);
        }
    }
    wait_ms20(79);
    return 1;
}

/* A day. RUN_END: go on with the next one. */
static uint8_t a_day(void)
{
    uint8_t r;

    car_colour = rnd() & 3;
    rules_new_day();
    v_papers();
    v_lives();
    newspaper();
    leg = LEG_OUT;
    do {
        r = ride_leg();
        if (r != RUN_END)
            return r;
        if (course)
            break;
        rules_leg_end();
    } while (1);
    bonus();
    s_fade();
    if (!results())
        return RUN_OVER;
    rules_day_end();
    s_fade();
    return RUN_END;
}

void *play_run(void)
{
    uint8_t r;

    eyes = 0xA778;                      /* the end of the list: nothing to show */
    lives = 6;
    papers = 12;
    title();
    boy_or_girl();
    for (;;) {
        rules_new_game();
        papers = 12;
        v_papers();
        menu();
        s_score();
        do {
            r = a_day();
        } while (r == RUN_END);
        if (r == RUN_OVER) {
            headline = 2;
            newspaper();
        }
        s_fade();
    }
}
