#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>
#include <stdbool.h>

// Speaker pin definition
#define SPEAKER_PIN   2       // OC1B (PB2) = Arduino D10
#define SPEAKER_PORT  PORTB
#define SPEAKER_DDR   DDRB

// Tone durations in milliseconds
#define TONE_SHORT    50
#define TONE_MEDIUM   150
#define TONE_LONG     500
#define TONE_VERY_LONG 1000

// Sound types
typedef enum {
    SOUND_KEYPRESS,       // Simple beep for key press
    SOUND_SUCCESS,        // Ascending jingle for unlock
    SOUND_FAIL,           // Descending tone for fail
    SOUND_LOCK,           // Lock jingle
    SOUND_ALARM,          // Alarm sound
    SOUND_ALERT           // Alert beep pattern
} SoundType;

// Initialize the speaker hardware (Timer1 PWM)
void speaker_init(void);

// Play a specific predefined sound
void speaker_play_sound(SoundType sound);

// Play a specific tone for a specified duration
void speaker_play_tone(uint16_t frequency, uint16_t duration_ms);

// Stop any current tone
void speaker_stop(void);

// Check if speaker is currently playing
bool speaker_is_playing(void);

#endif // SPEAKER_H