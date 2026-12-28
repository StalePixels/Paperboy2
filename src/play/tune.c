/* The title tune, from the original's data: two voices on an AY and drums as
 * samples. docs/map.md has the format. */
#include <stdint.h>
#include <z80.h>

#include "game/game.h"
#include "play/tune.h"

typedef struct {
    uint16_t list, at;          /* the list of parts, and the place in a part */
    uint8_t left;               /* ticks until the next note */
    uint8_t length;             /* ticks of a note */
    uint8_t note, move, slide;
    uint8_t width, fade, fade_n;    /* the pulse gets thinner every `fade` ticks */
    uint8_t on;
} voice_t;

static voice_t voice[3];
static uint8_t tempo, odd, over;
static uint8_t part_of_tick;

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void next_part(voice_t *v)
{
    uint16_t p = ORIG16(v->list);

    if (!p) {
        v->list = ORIG16(v->list + 2);
        p = ORIG16(v->list);
    }
    v->at = p;
    v->list += 2;
}

void tune_begin(void)
{
    uint8_t i;

    tempo = ORIG8(0xFC02);
    for (i = 0; i != 3; ++i) {
        voice[i].list = ORIG16(0xFC03 + i + i);
        voice[i].left = 1;
        voice[i].length = 1;
        voice[i].move = voice[i].slide = voice[i].on = 0;
        voice[i].fade = i ? 4 : 2;
        next_part(voice + i);
    }
    odd = over = part_of_tick = 0;
    ay(7, 0x3C);                        /* tones on A and B */
}

static void set_note(voice_t *v, uint8_t n)
{
    v->note = n;
    v->width = ORIG8(0xFBD4 + (uint8_t)(n + v->move)) >> (v == voice ? 3 : 2);
    v->fade_n = 0;
    v->on = 1;
}

/* Reads until a note, a rest or a drum. */
static void next_note(voice_t *v, uint8_t drums)
{
    uint8_t c;

    for (;;) {
        c = ORIG8(v->at);
        ++v->at;
        if (c >= 0xE0) {
            v->length = (c - 0xDF) * tempo;
            continue;
        }
        if (c == 0x80) {
            next_part(v);
            continue;
        }
        if (drums) {
            if (c == 0x82)
                v_sound(SND_DRUM);
            else if (c == 0x84 || c == 0x85)
                v_sound(SND_HAT);
            break;
        }
        if (c < 0x80) {
            set_note(v, c);
            break;
        }
        switch (c) {
        case 0x81:
            v->on = 0;
            break;
        case 0x82:
            v->fade = ORIG8(v->at);
            ++v->at;
            continue;
        case 0x83:
            break;
        case 0x84:
            v->move = ORIG8(v->at);
            ++v->at;
            continue;
        case 0x85:
            over = 1;
            return;
        case 0x86:
            v->slide = 0xFF;
            continue;
        case 0x87:
            v->slide = 1;
            continue;
        }
        break;
    }
    v->left = v->length;
}

static void tick(void)
{
    uint8_t i;
    voice_t *v = voice;

    odd ^= 1;
    for (i = 0; i != 3; ++i, ++v) {
        if (!--v->left) {
            v->slide = 0;
            next_note(v, i == 2);
            continue;
        }
        if (i == 2)
            continue;
        if (v->slide && odd)
            set_note(v, v->note + v->slide);
        if (++v->fade_n >= v->fade) {
            v->fade_n = 0;
            if (v->width > 1)
                --v->width;
        }
    }
}

static void play(uint8_t i)
{
    static const uint8_t loud[] = { 0, 5, 7, 8, 9, 9, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13 };
    voice_t *v = voice + i;
    uint16_t n = ORIG8(0xFBD4 + (uint8_t)(v->note + v->move));
    uint16_t period = (n * 105 >> 4) + 5;       /* a turn of the original's loop is 207 T */

    ay(i + i, (uint8_t)period);
    ay(i + i + 1, (uint8_t)(period >> 8));
    ay(8 + i, v->on ? loud[v->width > 15 ? 15 : v->width] : 0);
}

/* Once a frame. 0 when the tune is over. */
uint8_t tune_frame(void)
{
    part_of_tick += frame_units;
    if (part_of_tick >= TUNE_TICK) {
        part_of_tick -= TUNE_TICK;
        tick();
        if (over)
            return 0;
        play(0);
        play(1);
    }
    return 1;
}

void tune_end(void)
{
    ay(8, 0);
    ay(9, 0);
    ay(7, 0x3F);
    sound_quiet();
}
