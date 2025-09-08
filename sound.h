#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>
#include <stddef.h>

/* Initialize speaker system */
void speaker_init(void);

/* Start a tone at `frequency` Hz indefinitely */
void speaker_play(uint32_t frequency);

/* Stop any currently playing tone */
void speaker_stop(void);

/* Play a sequence of tones (melody) in non-blocking mode */
typedef struct {
    uint32_t frequency; // Hz, 0 = rest
    uint32_t duration;  // milliseconds
} melody_note_t;

void speaker_play_melody(const melody_note_t* melody, size_t count);

/* Must be called from PIT handler every tick */
void speaker_tick(void);

#endif
