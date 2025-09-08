#include "sound.h"
#include "io.h"
#include "pit.h"
#include <stdint.h>

/* Ports */
#define PIT_CHANNEL2 0x42
#define PIT_COMMAND  0x43
#define SPEAKER_CTRL 0x61
#define PIT_FREQ     1193182U

/* Current tone state */
static volatile uint32_t tone_frequency = 0;
static volatile uint32_t tone_ticks_remaining = 0;

/* Melody state */
static const melody_note_t* current_melody = NULL;
static volatile size_t melody_index = 0;
static volatile size_t melody_count = 0;

/* Enable/disable speaker helper */
static void speaker_enable(void) {
    uint8_t tmp = inb(SPEAKER_CTRL);
    tmp |= 3;  // set bits 0 and 1
    outb(SPEAKER_CTRL, tmp);
}

static void speaker_disable(void) {
    uint8_t tmp = inb(SPEAKER_CTRL);
    tmp &= ~3;
    outb(SPEAKER_CTRL, tmp);
}

/* Set PIT channel 2 for a given frequency */
static void set_frequency(uint32_t freq) {
    if (freq == 0) {
        speaker_disable();
        return;
    }

    uint16_t divisor = (uint16_t)(PIT_FREQ / freq);
    outb(PIT_COMMAND, 0xB6); // channel 2, lo/hi byte, mode 3
    outb(PIT_CHANNEL2, divisor & 0xFF);
    outb(PIT_CHANNEL2, (divisor >> 8) & 0xFF);
    speaker_enable();
}

/* --- Public API --- */

void speaker_init(void) {
    speaker_stop();
    tone_frequency = 0;
    tone_ticks_remaining = 0;
}

void speaker_play(uint32_t frequency) {
    tone_frequency = frequency;
    tone_ticks_remaining = 0xFFFFFFFF; // indefinite
    set_frequency(frequency);
}

void speaker_stop(void) {
    tone_frequency = 0;
    tone_ticks_remaining = 0;
    speaker_disable();
}

/* Start a melody sequence */
void speaker_play_melody(const melody_note_t* melody, size_t count) {
    current_melody = melody;
    melody_count = count;
    melody_index = 0;

    if (melody_count > 0) {
        tone_frequency = melody[0].frequency;
        tone_ticks_remaining = melody[0].duration;
        set_frequency(tone_frequency);
    }
}

/* Called from PIT handler every tick (non-blocking) */
void speaker_tick(void) {
    if (tone_ticks_remaining > 0) {
        tone_ticks_remaining--;
        if (tone_ticks_remaining == 0) {
            if (current_melody && melody_index + 1 < melody_count) {
                melody_index++;
                tone_frequency = current_melody[melody_index].frequency;
                tone_ticks_remaining = current_melody[melody_index].duration;
                set_frequency(tone_frequency);
            } else {
                // End of tone or melody
                speaker_stop();
            }
        }
    }
}
