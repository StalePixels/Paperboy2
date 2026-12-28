/* Start-up, the loads, and what must always be in memory: the interrupt, the
 * window, and the calls from bank to bank. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "palette/palette.h"
#include "game/game.h"
#include "show/show.h"

volatile uint16_t clock;
uint8_t frame_units;
uint8_t girl, car_colour;
uint8_t rom_font[768];
uint8_t sprite_group[SPRITES];
uint8_t piece_group[8 * 4 + 36];
uint16_t t_message, t_heart;
text_t text_at;
sample_t samples[SOUNDS];

/* 32 bytes, 32-byte aligned: the vectors of the interrupt. */
static uint8_t vectors_space[63];

void window(uint8_t page) __z88dk_fastcall
{
    ZXN_WRITE_MMU3(page);
}

/* --- the interrupt ---------------------------------------------------------
 *
 * A sample is one byte for each video line. The copper writes it to the DAC,
 * and the interrupt gives the copper the bytes of the next frame. It starts
 * at the line after the interrupt, so the copper never reaches it. */
#define QUEUE 4
static uint8_t queue[QUEUE], queued;
static uint16_t left;                   /* bytes of the sample that plays */
static const uint8_t *from;
static uint8_t from_page, running;       /* running: the copper runs */
static uint16_t lines, first_line;

static const uint8_t *feed_from;
static uint16_t feed_line;
static uint8_t feed_n;

/* Writes feed_n (1 to 256 as 0) lines from feed_line on. */
static void feed(void) __naked
{
    /* for each line: WAIT(line, 0), MOVE(0x2D, *feed_from++) to NextReg 0x60 */
    __asm
        ld hl, (_feed_line)
        ld a, h
        or 0x80
        ld d, a                     ; the high byte of the wait
        ld e, l
        add hl, hl
        add hl, hl                  ; four bytes a line
        ld a, l
        nextreg 0x61, a
        ld a, h
        or 0xC0                     ; the list starts again at each frame
        nextreg 0x62, a
        ld hl, (_feed_from)
        ld bc, 0x243B
        ld a, 0x60
        out (c), a
        inc b                       ; 0x253B
        ld a, (_feed_n)
        ex af, af
    feed_loop:
        out (c), d
        out (c), e
        inc e
        ld a, 0x2D
        out (c), a
        ld a, (hl)
        inc hl
        out (c), a
        ex af, af
        dec a
        jr z, feed_end
        ex af, af
        jp feed_loop
    feed_end:
        ld (_feed_from), hl
        ret
    __endasm;
}

static void feed_lines(uint16_t line, uint16_t end)
{
    uint16_t n;

    while (line < end) {
        n = (line < 256 && end > 256 ? 256 : end) - line;
        feed_line = line;
        feed_n = (uint8_t)n;
        feed();
        line += n;
    }
}

static void tick(void)
{
    uint8_t old, n;

    clock += frame_units;
    if (!left) {
        if (running) {
            ZXN_NEXTREG(REG_COPPER_CONTROL_H, 0);
            ZXN_NEXTREG(0x2D, 0x80);
            running = 0;
        }
        if (!queued)
            return;
        n = queue[0];
        --queued;
        queue[0] = queue[1];
        queue[1] = queue[2];
        queue[2] = queue[3];
        left = samples[n].len;
        from = WINDOW + samples[n].off;
        from_page = samples[n].page;
        if (!left)
            return;
    }
    old = sp_mmu_slot_get(3);
    if (running) {
        window(from_page);
        feed_from = from;
    } else {
        /* A copper that stands still starts at line 0 of the next frame, so
         * the lines before it get the silence after the longest sample. */
        window(PAGE_SAMPLES);
        feed_from = WINDOW + samples[SND_CRASH].len;
    }
    feed_lines(first_line, lines);
    if (!running) {
        running = 1;
        window(from_page);
        feed_from = from;
        left += lines - first_line;
    }
    feed_lines(0, first_line);
    from = feed_from;
    window(old);
    left = left > lines ? left - lines : 0;
}

void v_sound(uint8_t n)
{
    if (queued != QUEUE) {
        intrinsic_di();
        queue[queued] = n;
        ++queued;
        intrinsic_ei();
    }
}

void sound_quiet(void)
{
    intrinsic_di();
    queued = 0;
    left = 0;
    intrinsic_ei();
}

void frame_wait(void)
{
    uint8_t now = (uint8_t)clock;

    while ((uint8_t)clock == now)
        ;
}

void wait_ms20(uint8_t n) __z88dk_fastcall
{
    uint16_t end = clock + (uint16_t)n * 6;

    while ((int16_t)(clock - end) < 0)
        ;
}

/* --- from bank to bank -----------------------------------------------------*/

#define SHOW_PAGE_LO SP_BANK16(BANK_SHOW)

void v_tile(uint16_t at) { sp_far16_ptr(view_tile, (void *)at, SHOW_PAGE_LO); }
void v_pass(void) { sp_far16(view_pass, SHOW_PAGE_LO); }
void v_crash_wait(void) { wait_ms20(79); }
void v_lives(void) { sp_far16(panel_lives, SHOW_PAGE_LO); }
void v_papers(void) { sp_far16(panel_papers, SHOW_PAGE_LO); }
void s_begin(uint8_t what) __z88dk_fastcall { sp_far16_u8(page_begin, what, SHOW_PAGE_LO); }
void s_fade(void) { sp_far16(page_fade, SHOW_PAGE_LO); }
void s_clear(uint8_t what) __z88dk_fastcall { sp_far16_u8(page_clear, what, SHOW_PAGE_LO); }
void s_rule(uint8_t line) __z88dk_fastcall { sp_far16_u8(page_rule, line, SHOW_PAGE_LO); }
void s_newspaper(void) { sp_far16(page_newspaper, SHOW_PAGE_LO); }
void s_message_off(void) { sp_far16(message_off, SHOW_PAGE_LO); }
void s_score(void) { sp_far16(panel_score, SHOW_PAGE_LO); }
void s_girl(void) { sp_far16(panel_girl, SHOW_PAGE_LO); }
void s_street(void) { sp_far16(view_start, SHOW_PAGE_LO); }

void s_pieces(uint8_t left_piece, uint8_t right_piece)
{
    text_at.row = left_piece;
    text_at.col = right_piece;
    sp_far16(panel_pieces, SHOW_PAGE_LO);
}

void s_text(uint16_t text, uint8_t row, uint8_t col, uint8_t colour, uint8_t flags)
{
    text_at.text = text;
    text_at.row = row;
    text_at.col = col;
    text_at.colour = colour;
    text_at.flags = flags;
    sp_far16(text_print, SHOW_PAGE_LO);
}

void s_char(uint8_t code, uint8_t row, uint8_t col, uint8_t colour, uint8_t flags)
{
    text_at.text = code;
    text_at.row = row;
    text_at.col = col;
    text_at.colour = colour;
    text_at.flags = flags;
    sp_far16(text_char, SHOW_PAGE_LO);
}

/* --- start-up --------------------------------------------------------------*/

static void load(uint8_t set, uint16_t at)
{
    load_palette(set, RPC_SELECT_SPRITES_PALETTE_1);
    window(PAGE_PALETTES);
    sp_pal_9bit_save(RPC_SELECT_SPRITES_PALETTE_1, 0, WINDOW + at, 0);
    window(MAP_PAGE);
}

int main(void)
{
    uint8_t nr08;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);

    if (load_group(GROUP_GAME) || load_group(GROUP_PANEL))
        for (;;)
            ;
    load(SET_WORLD, 0);
    load(SET_PANEL, 512);
    load_palette(SET_THINGS, RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(SET_PANEL, RPC_SELECT_TILEMAP_PALETTE_0);

    /* The font of the 48K ROM: a letter is wider by one pixel. */
    {
        const uint8_t *p = (const uint8_t *)0x3D00;
        uint16_t i;

        for (i = 0; i != 768; ++i, ++p)
            rom_font[i] = *p | *p << 1;
    }

    frame_units = sp_video_is_60hz() ? 5 : 6;
    lines = frame_units == 6 ? 312 : 262;
    first_line = frame_units == 6 ? 252 : 230;
    sp_far8(setup_run, PAGE_SETUP);

    /* The files are not read again: the original takes the place of the ROM and
     * of the system variables. */
    ZXN_WRITE_MMU0(PAGE_ORIG_A000);
    ZXN_WRITE_MMU1(PAGE_ORIG_C000);
    ZXN_WRITE_MMU2(PAGE_ORIG_E000);
    window(PAGE_ORIG_8000);
    memcpy((void *)(LOW_TEXT(LOW_TEXTS) - 0xA000), WINDOW + LOW_TEXTS - 0x8000, LOW_TEXTS_LEN);
    nr08 = ZXN_READ_REG(REG_PERIPHERAL_3) | 0x0A;       /* DACs, three AY chips */
    ZXN_WRITE_REG(REG_PERIPHERAL_3, nr08);
    ZXN_NEXTREG(0x2D, 0x80);
    sp_irq_im2_on((void *)(((uint16_t)vectors_space + 31) & 0xFFE0), tick);

    sp_far16(play_run, SP_BANK16(BANK_PLAY));
    for (;;)
        ;
}
