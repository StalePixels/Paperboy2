/* The rules on this computer, for lockstep.py. */
#include "../../src/rules/state.c"
#include "../../src/rules/rules.c"
uint8_t orig_mem[65536];
uint16_t sounds, passes;
uint8_t noises = 1;     /* 0: as the program for the Next, where a sound takes no random number */
/* The noises of the original take their random numbers from the game's. */
void v_sound(uint8_t n)
{
    uint16_t i = n == SND_GLASS ? 400 : n == SND_SPLASH ? 200 : 0;

    sounds |= 1 << n;
    while (noises && i--)
        rnd();
}
void v_tile(uint16_t at) { (void)at; }
void v_pass(void) { ++passes; }
void v_crash_wait(void) {}
void v_lives(void) {}
void v_papers(void) {}
uint8_t t_starts(void) { return starts_n; }
uint16_t t_start(uint8_t n) { return starts[n].trigger; }
uint8_t t_under(uint8_t n) { return under[n]; }
