/* The state of the game. It is in main memory: every bank reads it. */
#include "rules/rules.h"

uint8_t map[MAP_W * MAP_H];
thing_t things[THINGS];
shown_t shown[THINGS + 1];
uint8_t shown_n;

uint16_t seed, week_seed;
uint8_t lives, day, street, headline, cheat;
uint8_t px, py, steer, leg, course, papers;
uint8_t jump, blink, counter, last_random;
uint8_t rider_sprite, rider_mirror;
uint16_t score, damage;
uint8_t score_add, damage_add;
uint8_t delivered, lost;
uint8_t in_keys;
box_t boxes[2][BOXES];
uint8_t boxes_n[2];
