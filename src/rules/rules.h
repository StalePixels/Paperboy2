/* The rules of the game: the rider, the streets, the papers and all that moves.
 * No hardware in here. docs/map.md has the rules in words.
 *
 * The rules read the original's tables through ORIG8 and ORIG16, with the
 * addresses of the original. They tell the rest of the program what happens
 * through the v_ functions, which are not here.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#ifdef HOST
extern uint8_t orig_mem[65536];
#define ORIG8(a)  (orig_mem[(uint16_t)(a)])
#else
/* The original's 0xA000 to 0xFFFF is always mapped, at 0x0000 to 0x5FFF. */
#define ORIG8(a)  (*(const uint8_t *)((uint16_t)(a) - 0xA000))
#endif
#define ORIG16(a) (ORIG8(a) | (uint16_t)ORIG8((a) + 1) << 8)

#define MAP_W 32
#define MAP_H 128
#define THINGS      20          /* the last PAPERS are thrown papers */
#define PAPERS      4
#define STARTS      64

typedef struct {
    uint8_t type, x, y, flags, delay;
    uint16_t anim, move;
    uint8_t spare, anim_n, move_n;
} thing_t;

/* What a pass shows. n is the number of the thing, or RIDER. */
#define RIDER THINGS
typedef struct {
    uint8_t n, sprite, mirror;
    int8_t col;                 /* of the window, -2 to 21 */
    int16_t line;               /* of the window, -16 to 120 */
} shown_t;

#define KEY_LEFT   1
#define KEY_RIGHT  2
#define KEY_FAST   4
#define KEY_SLOW   8
#define KEY_THROW  16

enum { SND_GLASS, SND_SPLASH, SND_TICK, SND_RING, SND_BUZZ, SND_CRASH, SND_STARS, SND_ALARM,
       SND_DRUM, SND_HAT, SOUNDS };
enum { LEG_OUT = 0xFF, LEG_BACK = 1 };
enum { RUN_ON, RUN_END, RUN_OVER, RUN_ABORT };     /* END: of a leg or a course */

extern uint8_t map[MAP_W * MAP_H];
extern thing_t things[THINGS];
extern shown_t shown[THINGS + 1];
extern uint8_t shown_n;

extern uint16_t seed;           /* of the random numbers */
extern uint16_t week_seed;
extern uint8_t lives, day, street, headline, cheat;
extern uint8_t px, py, steer, leg, course, papers;
extern uint8_t jump, blink, counter, last_random;
extern uint8_t rider_sprite, rider_mirror;
extern uint16_t score, damage;
extern uint8_t score_add, damage_add;
extern uint8_t delivered, lost;
extern uint8_t in_keys;         /* KEY_* that are down */

/* The mailboxes of the week, out then back. An address in the map of the
 * original, and 1 for a non-subscriber. */
#define BOXES 12
typedef struct { uint16_t at; uint8_t other; } box_t;
extern box_t boxes[2][BOXES];
extern uint8_t boxes_n[2];

uint8_t rnd(void);
void rules_new_game(void);
void rules_new_day(void);
void rules_leg_start(void);     /* makes the map for leg and course */
void rules_leg_boxes(void);     /* puts the mailboxes of the list on the map */
uint8_t rules_pass(void);       /* RUN_* */
void rules_leg_end(void);       /* counts, then the next leg or the course */
void rules_clear_run(void);
uint8_t rules_day_end(void);    /* 1: a new street */

/* The rest of the program. */
void v_sound(uint8_t n);
void v_tile(uint16_t at);       /* a tile of the map changed */
void v_pass(void);              /* the pass is ready: show it */
void v_crash_wait(void);        /* the still picture after a crash */
void v_lives(void);
void v_papers(void);

#endif
