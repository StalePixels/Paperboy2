/* Makes the samples from the times of the original's loops. The original holds
 * the speaker on and off for a number of T-states, and a sample is the part of
 * SAMPLE_T T-states in which it is on. docs/map.md has the sounds. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "sound/effects.h"

#define SAMPLE_T 224            /* 3.5 MHz / 15625 */
#define PAD      320            /* silence after each: more than the lines of a frame */

static uint8_t page;
static uint8_t *at;
static uint8_t full, on_part;   /* of the sample that is not complete */
static uint16_t noise = 0xACE1;

static void put(void)
{
    *at = 0x40 + (uint8_t)((uint16_t)on_part * 147 >> 8);
    ++at;
    full = on_part = 0;
}

/* The speaker is on or off for t T-states. */
static void hold(uint8_t on, uint16_t t)
{
    uint8_t room;

    while (t) {
        room = SAMPLE_T - full;
        if (t < room) {
            full += (uint8_t)t;
            if (on)
                on_part += (uint8_t)t;
            return;
        }
        t -= room;
        if (on)
            on_part += room;
        put();
    }
}

static void begin(uint8_t n, uint8_t in_page)
{
    if (in_page != page) {
        page = in_page;
        at = WINDOW;
        window(page);
    }
    samples[n].page = page;
    samples[n].off = (uint16_t)(at - WINDOW);
}

static void end(uint8_t n)
{
    uint16_t i;

    if (full)
        put();
    samples[n].len = (uint16_t)(at - WINDOW) - samples[n].off;
    for (i = PAD; i; --i, ++at)
        *at = 0x80;
}

/* The tone of the ROM: DE and HL as the original gives them. */
static void tone(uint8_t cycles, uint16_t pitch)
{
    uint16_t half = (pitch << 2) + 120;
    uint8_t n = cycles;

    do {
        hold(0, half);
        hold(1, half);
    } while (n--);
}

static void notes(uint8_t n, uint8_t in_page, uint16_t list, uint8_t count)
{
    begin(n, in_page);
    for (; count; --count, list += 4)
        tone(ORIG8(list), ORIG16(list + 2));
    end(n);
}

static uint8_t random(void)
{
    noise = noise >> 1 ^ (noise & 1 ? 0xB400 : 0);
    return (uint8_t)noise;
}

/* A loop of DJNZ, where 0 is 256 turns. */
static uint16_t turns(uint8_t b)
{
    return b ? (uint16_t)b * 13 - 5 : 3323;
}

static void crackle(uint8_t n, uint8_t in_page, uint8_t count, uint8_t mask)
{
    begin(n, in_page);
    for (; count; --count) {
        hold(0, 235 + turns(random() & mask));
        hold(1, 258 + turns(random() & mask));
    }
    end(n);
}

void effects_make(void)
{
    uint8_t i, level;
    const uint8_t *rom;

    /* The drums of the tune take their noise from the ROM, which is still at 0. */
    begin(SND_DRUM, PAGE_SAMPLES + 1);
    for (i = 20; i; --i) {
        level = *(const uint8_t *)(0x1480 + i) & 0x18;
        hold(level & 0x10, 40 + (level ? (uint16_t)level * 20 : 5120));
    }
    end(SND_DRUM);
    begin(SND_HAT, PAGE_SAMPLES + 1);
    for (rom = (const uint8_t *)0x5C; *rom; ++rom)
        hold(*rom & 0x10, 120);
    end(SND_HAT);

    ZXN_WRITE_MMU2(PAGE_ORIG_E000);     /* for ORIG8 from 0xE000 up */
    notes(SND_CRASH, PAGE_SAMPLES, 0xEDBF, 4);
    notes(SND_ALARM, PAGE_SAMPLES + 2, 0xEDDF, 2);
    notes(SND_STARS, PAGE_SAMPLES + 3, 0xEDCF, 4);
    crackle(SND_GLASS, PAGE_SAMPLES + 3, 200, 3);
    crackle(SND_SPLASH, PAGE_SAMPLES + 4, 100, 7);

    begin(SND_TICK, PAGE_SAMPLES + 4);
    for (i = 4; i; --i) {
        hold(1, ((uint16_t)(random() & 0x7F) << 4) + 24);
        hold(0, ((uint16_t)(random() & 0x7F) << 4) + 45);
    }
    end(SND_TICK);

    begin(SND_RING, PAGE_SAMPLES + 4);
    for (i = 0; i != 5; ++i)
        tone(3, 0x28 * (i + 1));
    end(SND_RING);

    begin(SND_BUZZ, PAGE_SAMPLES + 4);
    for (i = 15; i; --i)
        tone(1, 0x1A4);
    hold(0, 2700);
    for (i = 15; i; --i)
        tone(1, 0x180);
    end(SND_BUZZ);
}
