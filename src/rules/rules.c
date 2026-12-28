#include <string.h>
#include "rules/rules.h"

static uint8_t half_y, half_x, slow_n, roll_n;  /* the moves that are left out */
static uint8_t throw_held, hit, no_crash_sprite;
static uint8_t under[6];

/* Things that start on the way, from the far end of the street back. */
static struct { uint8_t trigger; uint16_t what; uint8_t x, y; } starts[STARTS];
static uint8_t starts_n;

/* seed = (254 * seed + 253) mod 65537, in the original's way. */
uint8_t rnd(void)
{
    uint32_t t = ((uint32_t)seed << 8) + 253 - seed - seed;
    uint8_t high = (uint8_t)(t >> 16);
    uint16_t low = (uint16_t)t;

    seed = low - high;
    if (low < high)
        ++seed;
    return high;
}

/* --- the map ---------------------------------------------------------------*/

#define AT(row, col) (((uint16_t)(row) << 5) | (col))

static uint8_t tile(uint16_t at)
{
    return at < sizeof map ? map[at] : ORIG8(0xA800 + at);
}

static void ground(void)
{
    uint8_t r, i, c;
    uint16_t from = course ? 0xB860 : 0xB840;
    uint8_t *row = map;

    for (r = 0; r != MAP_H; ++r, row += MAP_W)
        for (i = 0; i != MAP_W; ++i) {
            c = r + i;
            if (leg == LEG_BACK)
                c = -c;
            row[c & 31] = ORIG8(from + i);
        }
}

static void put_block(uint16_t from, uint8_t row, uint8_t col)
{
    uint8_t w = ORIG8(from), h = ORIG8(from + 1), c, i;
    uint16_t at;

    from += 5;
    for (; h; --h, ++row) {
        at = AT(row, 0);
        c = leg == LEG_BACK ? -col : col;
        for (i = w; i; --i) {
            map[at | (c & 31)] = ORIG8(from);
            ++from;
            if (leg == LEG_BACK)
                --c;
            else
                ++c;
        }
    }
}

static void put_box(uint16_t block, uint8_t row, uint8_t col)
{
    uint8_t c = ORIG8(block + 3), n = leg == LEG_BACK, other;

    if (c == 0xFF)
        return;
    other = rnd() >= 0xAF;
    if (day)
        return;
    c += col;
    if (leg == LEG_BACK)
        c = -c;
    if (boxes_n[n] == BOXES)
        return;
    boxes[n][boxes_n[n]].at = 0xA800 + AT((uint8_t)(ORIG8(block + 4) + row), c & 31);
    boxes[n][boxes_n[n]].other = other;
    ++boxes_n[n];
}

static void put_starts(uint16_t list, uint8_t row, uint8_t col)
{
    uint8_t v, y;

    while ((v = ORIG8(list)) != 0xFF) {
        if (v == 0x80) {
            if (day < ORIG8(list + 1))
                return;
            list += 2;
            v = ORIG8(list);
        }
        if (starts_n == STARTS)
            return;
        y = row + row - 12 + v;
        starts[starts_n].y = y;
        starts[starts_n].trigger = y + 20;
        starts[starts_n].what = ORIG16(list + 1);
        starts[starts_n].x = (uint8_t)(col + col + ORIG8(list + 3) - 8) & 63;
        ++starts_n;
        list += 4;
    }
}

static void blocks(void)
{
    uint16_t keep = seed, entry, block, list;
    uint8_t row = 8, next, last = 0, n, col;

    seed = week_seed;
    if (leg == LEG_BACK)
        seed = ((seed + 0x100) & 0xFF00) | (uint8_t)(seed + 1);
    if (!course && !day)
        boxes_n[leg == LEG_BACK] = 0;
    starts_n = 0;
    for (;;) {
        if (course) {
            entry = 0xD825 + ((rnd() & 1) << 2);
        } else {
            do {
                n = rnd() & 15;
            } while (n >= 10 || n == last);
            last = n;
            entry = 0xD82D + (n << 2);
        }
        block = ORIG16(entry);
        list = ORIG16(entry + 2);
        next = row + ORIG8(block + 1) + 4;
        if (next >= 0x78)
            break;
        col = (uint8_t)((row & 31) + ORIG8(block + 2)) & 31;
        put_block(block, row, col);
        put_box(block, row, col);
        if (list)
            put_starts(list, row, col);
        row = next;
    }
    seed = keep;
}

/* The next tile of a row, back to its start after the end. */
static uint16_t right_of(uint16_t at)
{
    return (at & ~31) | ((at + 1) & 31);
}

/* Puts one obstacle at a place of 2 x 2 tiles of grass. Returns where to go on:
 * after a tile that is not grass, the original goes on from that tile, which can
 * be in the row below. */
static uint8_t cone;

static uint16_t obstacle(uint16_t at)
{
    uint16_t next = right_of(at), below = at + 32;
    uint8_t v;

    cone = 0;
    if (map[at] != 0x0B)
        return at;
    if (map[next] != 0x0B)
        return next;
    if (map[below] != 0x0B)
        return below;
    if (map[right_of(below)] != 0x0B)
        return right_of(below);
    v = rnd();
    if (v < 0x3C) {
        map[at] = 0xF7;
        map[below] = 0xF8;
    } else if (v < 0x7D) {
        map[at] = 0x0D;
    } else {
        map[at] = 0x0C;
        map[next] = 0xF2;
        cone = 1;
    }
    return at;
}

static void obstacles(void)
{
    uint16_t keep = seed, at = AT(4, 0);
    uint8_t rows, n, limit = 0x50 + (day << 3);

    seed = week_seed;
    for (rows = 24; rows; --rows) {
        for (n = 32; n; --n) {
            if (rnd() < limit) {
                at = obstacle(at);
                if (cone) {
                    at = right_of(at);
                    if (!--n)
                        break;
                }
            }
            at = right_of(at);
            if (!--n)
                break;
            at = right_of(at);
        }
        at = right_of(at + 128);
    }
    seed = keep;
}

/* --- things ----------------------------------------------------------------*/

static thing_t *free_place(uint8_t first, uint8_t n)
{
    thing_t *t = things + first;

    for (; n; --n, ++t)
        if (!t->type)
            return t;
    return 0;
}

/* The seven bytes of a template after its type. */
static void from_template(thing_t *t, uint16_t what)
{
    t->type = ORIG8(what);
    t->flags = ORIG8(what + 1);
    t->delay = ORIG8(what + 2);
    t->anim = ORIG16(what + 3);
    t->move = ORIG16(what + 5);
    t->spare = ORIG8(what + 7);
}

static void start_things(void)
{
    thing_t *t;

    while (starts_n && py < starts[starts_n - 1].trigger) {
        t = free_place(0, THINGS - PAPERS);
        if (!t)
            return;
        --starts_n;
        from_template(t, starts[starts_n].what);
        if (t->type == 14)
            v_sound(SND_ALARM);
        t->x = starts[starts_n].x;
        t->y = starts[starts_n].y;
        t->anim_n = t->move_n = 0;
    }
}

static void throw_paper(void)
{
    thing_t *t;

    if (!papers)
        return;
    if (!(in_keys & KEY_THROW)) {
        throw_held = 0;
        return;
    }
    if (throw_held)
        return;
    t = free_place(THINGS - PAPERS, PAPERS);
    if (!t)
        return;
    throw_held = 1;
    from_template(t, leg == LEG_OUT ? 0xE8B6 : 0xE8BE);
    t->x = 10;
    t->y = 20;
    t->anim_n = t->move_n = 0;
    if (cheat)
        return;
    --papers;
    v_papers();
    v_sound(SND_TICK);
}

static void step_to_rider(thing_t *t)
{
    uint8_t d;

    if (counter & 1)
        return;
    if ((t->flags & 0x80) && rnd() >= 0x2D)
        return;
    d = px - t->x;
    if (d & 0x80) {
        t->flags |= 1;
        --t->x;
    } else if (d) {
        t->flags &= ~1;
        ++t->x;
    }
    d = py - t->y;
    if (d & 0x80)
        --t->y;
    else if (d)
        ++t->y;
}

static void move_thing(thing_t *t)
{
    uint16_t s;
    uint8_t v, w;

    if (t->delay && !--t->delay) {
        t->type = 0;
        return;
    }
    if (t->flags & 4) {
        step_to_rider(t);
        return;
    }
    s = t->move;
    if (!s)
        return;
    for (;;) {
        v = ORIG8(s);
        ++s;
        switch (v) {
        case 0x7A:                      /* writes to the original's memory: no script has it */
            s += 3;
            continue;
        case 0x7B:
            t->flags ^= 2;
            continue;
        case 0x7C:
            t->flags ^= 1;
            continue;
        case 0x7D:
            t->type = 0;
            return;
        case 0x7F:
            if (!t->move_n) {
                s += 2;
                continue;
            }
            --t->move_n;
            /* no break */
        case 0x7E:
            s = ORIG16(s);
            continue;
        case 0x80:
            t->move_n = ORIG8(s) - 1;
            ++s;
            continue;
        }
        break;
    }
    w = ORIG8(s);
    ++s;
    if ((t->flags & 0x12) == 0x12)
        w = -w;
    t->x += v;
    t->y += w;
    t->move = s;
}

static uint8_t sprite_of(thing_t *t)
{
    uint16_t s = t->anim;
    uint8_t v;

    if ((s >> 8) == 0xFF)
        return (uint8_t)s;
    for (;;) {
        v = ORIG8(s);
        ++s;
        if (v < 0x79)
            break;
        if (v == 0x80) {
            t->anim_n = ORIG8(s) - 1;
            ++s;
        } else if (v == 0x7D) {
            t->type = 0;
        } else if (v == 0x7E) {
            s = ORIG16(s);
        } else if (v == 0x7F) {
            if (t->anim_n) {
                --t->anim_n;
                s = ORIG16(s);
            } else {
                s += 2;
            }
        } else {
            return (uint8_t)s;
        }
    }
    t->anim = s;
    return v;
}

static void hit_rider(thing_t *t)
{
    uint8_t d;

    if (blink || hit || t->type >= 0x18)
        return;
    d = leg == LEG_BACK ? -px - 17 : px;
    d = (d - t->x + 1) & 63;
    if (d > 2)
        return;
    d = py - t->y + 1;
    if (d > 3)
        return;
    if (t->type == 22) {
        papers = 12;
        v_papers();
        t->type = 0;
        score_add += 25;
        v_sound(SND_BUZZ);
        return;
    }
    if (t->type == 14 || t->type == 3)
        no_crash_sprite = 1;
    hit = 1;
}

/* A paper hit something on the map: what flies off is a thing of its own. */
static void splash(thing_t *paper, uint16_t what)
{
    thing_t *t;
    uint8_t x = paper->x, y = paper->y;

    paper->type = 0;
    t = free_place(0, THINGS - PAPERS);
    if (!t)
        return;
    if (what == 0xE936)
        score_add += 10;
    from_template(t, what);
    x += px - 9;
    if (leg == LEG_BACK)
        x = (uint8_t)(-x - 17) & 63;
    t->x = x;
    t->y = y + py - 22;
}

static void break_window(uint16_t at)
{
    if (at < sizeof map) {
        map[at] -= 0x52;
        v_tile(at);
    }
}

static void paper_on_map(thing_t *t)
{
    uint16_t at;
    uint8_t v;

    if (t->type != 0x18)
        return;
    at = AT((uint8_t)(py + t->y - 8) >> 1, ((uint8_t)(px + t->x) >> 1) & 31);
    if (leg == LEG_BACK)
        --at;
    v = tile(at);
    if (v == 0x28 || v == 0x0D) {
        if (v == 0x28)
            v_sound(SND_BUZZ);
        if (at < sizeof map) {
            map[at] = v == 0x28 ? 0xFF : 0x1D;
            v_tile(at);
        }
        v_sound(SND_STARS);
        splash(t, 0xE936);
        return;
    }
    if (v < 0x2F)
        return;
    if (v >= 0xBE && v <= 0xC1) {
        break_window(at);
        break_window(v == 0xC1 ? at - 32 : at + 32);
        headline = 4;
        damage_add += 2;
        v_sound(SND_GLASS);
        t->type = 0;
        return;
    }
    v_sound(SND_SPLASH);
    damage_add += 5;
    splash(t, 0xE92E);
}

static void papers_on_thing(thing_t *t)
{
    thing_t *p = things + THINGS - PAPERS;
    uint8_t n, a;

    if (!t->type || t->type >= 21)
        return;
    for (n = PAPERS; n; --n, ++p) {
        if (p->type != 0x18)
            continue;
        a = px + p->x - 11;
        if (leg == LEG_BACK)
            a = -a - 17;
        a &= 63;
        if (a >= t->x || (uint8_t)(a + 5) < t->x)
            continue;
        a = py + p->y - 26;
        if (leg == LEG_BACK)
            a += 3;
        if (a >= t->y || (uint8_t)(a + 5) < t->y)
            continue;
        p->type = 0;
        switch (t->type) {
        case 1:
            score_add += 50;
            t->anim = 0xE844;
            v_sound(SND_GLASS);
            return;
        case 9:
            t->anim = (t->anim & 0xFF00) | 0x2B;
            t->type = 0x19;
            damage_add += 25;
            v_sound(SND_SPLASH);
            return;
        case 6:
            score_add += 75;
            headline = 3;
            t->move = 0;
            t->type = 0x19;
            v_sound(SND_BUZZ);
            return;
        case 5:
            t->anim = 0xE800;
            break;
        case 7:
            t->anim = 0xFF2C;
            break;
        case 4:
        case 8:
        case 13:
            break;
        default:
            continue;                   /* the paper is lost */
        }
        score_add += 25;
        t->move = 0;
        v_sound(SND_RING);
        return;
    }
}

static void show(uint8_t n, uint8_t sprite, uint8_t mirror, uint8_t col, int16_t line)
{
    shown_t *s = shown + shown_n;

    s->n = n;
    s->sprite = sprite;
    s->mirror = mirror;
    s->col = (int8_t)(col - 2);
    s->line = line;
    ++shown_n;
}

static void run_things(void)
{
    thing_t *t = things;
    uint8_t n, col, row, sprite, mirror;

    shown_n = 0;
    for (n = 0; n != THINGS; ++n, ++t) {
        if (!t->type)
            continue;
        if (t->type >= 0x1A) {
            t->type = 0;
            continue;
        }
        move_thing(t);
        if (!t->type)
            continue;
        hit_rider(t);
        if (!t->type)
            continue;
        if (t->flags & 0x20) {
            col = t->x & 63;
            row = t->y;
            if (col >= 0x18 || row < 6)
                continue;
        } else {
            col = leg == LEG_BACK ? -t->x - 17 : t->x;
            col = (uint8_t)(col - px + 10) & 63;
            if (col >= 0x18)
                continue;
            if ((uint8_t)(py + 4) < t->y) {
                t->type = 0;
                continue;
            }
            row = t->y - py + 20;
            if (row < 6)
                continue;
        }
        if (row >= 0x18) {
            t->type = 0;
            continue;
        }
        paper_on_map(t);
        papers_on_thing(t);
        sprite = sprite_of(t);
        if (!t->type)
            continue;
        mirror = t->flags & 1;
        if (sprite != 0x0B && leg == LEG_BACK)
            mirror ^= 1;
        show(n, sprite, mirror, col, ((int16_t)row << 3) - 64);
    }
}

/* --- the rider -------------------------------------------------------------*/

static void look_under(void)
{
    uint16_t at = AT(((uint8_t)(py - 1) >> 1) + 6, (((uint8_t)(px - 1) >> 1) + 4) & 31);
    uint8_t i;

    for (i = 0; i != 3; ++i) {
        under[i] = tile(at + i);
        under[i + 3] = tile(at + 32 + i);
    }
}

static uint8_t straight(void)
{
    return leg == LEG_OUT ? 1 : 5;
}

/* The place across the street: 0x13 or 0x1B is the middle of the pavement. */
static uint8_t across(void)
{
    return (uint8_t)(leg == LEG_BACK ? px + py : px - py - 1) & 63;
}

/* One life less, and back to the pavement. */
static uint8_t lose_life(void)
{
    uint8_t d;

    no_crash_sprite = 0;
    if (course)
        return RUN_END;
    if (!cheat) {
        if (!lives)
            return RUN_OVER;
        --lives;
        v_lives();
    }
    py = py > 7 ? py - 7 : 0;
    for (;;) {
        run_things();
        v_pass();
        d = across() - (leg == LEG_OUT ? 0x13 : 0x1B);
        if (!d)
            break;
        if (d & 0x80)
            ++px;
        else
            --px;
    }
    steer = straight();
    blink = 12;
    return RUN_ON;
}

static uint8_t crash(void)
{
    run_things();
    if (!no_crash_sprite)
        show(RIDER, 9, rider_mirror, 10, 96);
    v_pass();
    v_sound(SND_CRASH);
    v_crash_wait();
    return lose_life();
}

static uint8_t ride(void)
{
    if (!py)
        return RUN_END;
    if (jump)
        steer = straight();
    else if (in_keys & KEY_LEFT) {
        if (steer)
            --steer;
    } else if (in_keys & KEY_RIGHT) {
        if (steer != 6)
            ++steer;
    } else if (steer != straight()) {
        if (steer < straight())
            ++steer;
        else
            --steer;
    }
    if (!(in_keys & KEY_FAST)) {
        if (in_keys & KEY_SLOW) {
            slow_n = (slow_n + 1) & 3;
            if (slow_n)
                return RUN_ON;
        } else {
            roll_n ^= 1;
            if (roll_n)
                return RUN_ON;
        }
    }
    if (course)
        ++score_add;
    if (!jump && under[4] >= 0x2F)
        return crash();
    switch (steer) {
    case 0:
    case 6:
        half_y ^= 1;
        if (half_y)
            --py;
        px += steer ? 1 : -1;
        break;
    case 1:
        --py;
        --px;
        break;
    case 5:
        --py;
        ++px;
        break;
    case 3:
        --py;
        break;
    default:                            /* 2 and 4 */
        --py;
        half_x ^= 1;
        if (half_x)
            px += steer == 4 ? 1 : -1;
    }
    return RUN_ON;
}

static uint8_t is_ramp(uint8_t t)
{
    return t == 0x0E || t == 0x0F || t == 0x17 || t == 0x1B || t == 0x1C || t == 0x1F;
}

static void show_rider(void)
{
    uint8_t line = 0xA0, sprite;

    if (jump) {
        --jump;
        line += ORIG8(0xA17A + jump);
    }
    sprite = jump ? 8 : rider_sprite + (counter & 1);
    if (blink) {
        --blink;
        if (!(blink & 1))
            return;
    }
    show(RIDER, sprite, rider_mirror, 10, (int16_t)line - 64);
}

uint8_t rules_pass(void)
{
    uint8_t r;

    if (!course)
        start_things();
    throw_paper();
    rider_sprite = ORIG8(0xEC8D + steer + steer);
    rider_mirror = ORIG8(0xEC8E + steer + steer) != 0;
    look_under();
    r = ride();
    if (r)
        return r;
    if (under[4] == 1 && (leg == LEG_OUT ? steer >= 2 : steer < 5)) {
        r = crash();
        if (r)
            return r;
    }
    if (!jump && (is_ramp(under[4]) || is_ramp(under[3]) || is_ramp(under[5]))) {
        jump = 9;
        score_add += 5;
    }
    if (!jump && under[4] == 0x22 && under[1] == 0x22) {
        run_things();
        show(RIDER, 0x15, rider_mirror, 10, 96);
        v_pass();
        v_crash_wait();
        r = lose_life();
        if (r)
            return r;
    }
    hit = 0;
    run_things();
    if (hit) {
        r = crash();
        if (r)
            return r;
    }
    show_rider();
    v_pass();
    last_random = rnd();
    ++counter;
    return RUN_ON;
}

/* --- legs, days and weeks --------------------------------------------------*/

void rules_new_game(void)
{
    score = damage = 0;
    score_add = damage_add = 0;
    week_seed = 1;
    lives = 6;
    day = street = headline = 0;
    px = py = 0;
    jump = blink = counter = 0;
    half_y = half_x = slow_n = roll_n = 0;
    throw_held = hit = no_crash_sprite = 0;
    leg = LEG_OUT;
    memset(boxes_n, 0, sizeof boxes_n);
    memset(boxes, 0xFF, sizeof boxes);
}

void rules_new_day(void)
{
    papers = 12;
    course = 0;
    delivered = lost = 0;
}

void rules_leg_start(void)
{
    uint8_t i;

    blink = jump = 0;
    for (i = 0; i != THINGS; ++i)
        things[i].type = 0;
    ground();
    blocks();
    if (course)
        obstacles();
    px = leg == LEG_OUT ? 0x0C : 0x22;
    py = 0xF0;
    steer = straight();
}

void rules_leg_boxes(void)
{
    uint8_t n = leg == LEG_BACK, i;

    for (i = 0; i != boxes_n[n]; ++i)
        if (!boxes[n][i].other)
            map[boxes[n][i].at - 0xA800] = 0x28;
}

void rules_leg_end(void)
{
    uint8_t n = leg == LEG_BACK, i;
    box_t *b = boxes[n];

    if (leg == LEG_OUT) {
        leg = LEG_BACK;
    } else {
        leg = LEG_OUT;
        course = 1;
    }
    for (i = boxes_n[n]; i; --i, ++b) {
        if (b->other)
            continue;
        if (map[b->at - 0xA800] == 0x28) {
            b->other = 1;
            ++lost;
        } else {
            ++delivered;
        }
    }
}

void rules_clear_run(void)
{
    uint8_t n, i;

    for (n = 0; n != 2; ++n)
        for (i = 0; i != boxes_n[n]; ++i)
            if (boxes[n][i].other && rnd() < 200) {
                boxes[n][i].other = 0;
                break;
            }
}

uint8_t rules_day_end(void)
{
    leg = LEG_OUT;
    lost = 0;
    if (++day != 6)
        return 0;
    day = 0;
    street = (street + 1) & 3;
    ++*(uint8_t *)&week_seed;           /* the low byte only, as the original does */
    headline = 1;
    return 1;
}
