#include "Speaker.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

// Global flag to track if sound is playing
static volatile bool sound_playing = false;

// Musical note frequency definitions
#define NOTE_C4  262
#define NOTE_CS4 277
#define NOTE_D4  294
#define NOTE_DS4 311
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_GS4 415
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_A5  880

// Initialize speaker using Timer1 for PWM
void speaker_init(void) {
    // Set speaker pin as output
    SPEAKER_DDR |= (1 << SPEAKER_PIN);
    
    // Set up Timer1 for PWM output on OC1B (PB2/D10)
    // Fast PWM mode, TOP = ICR1
    TCCR1A = (1 << COM1B1) | (0 << COM1B0) | (1 << WGM11) | (0 << WGM10);
    TCCR1B = (1 << WGM13) | (1 << WGM12);
    
    // Ensure the speaker is off initially
    speaker_stop();
}

// Set frequency for Timer1
static void set_frequency(uint16_t frequency) {
    uint16_t icr_value;
    
    if (frequency == 0) {
        // Turn off PWM by disconnecting OC1B
        TCCR1A &= ~((1 << COM1B1) | (1 << COM1B0));
        return;
    }
    
    // Reconnect OC1B if it was disconnected
    TCCR1A |= (1 << COM1B1);
    
    // Calculate ICR value for desired frequency
    // F_CPU / (prescaler * desired_freq * 2) - 1
    icr_value = (F_CPU / (frequency * 2)) - 1;
    
    // Set TOP value
    ICR1 = icr_value;
    
    // Set 50% duty cycle
    OCR1B = icr_value / 2;
}

// Start timer with appropriate prescaler
static void start_timer(void) {
    // No prescaler (clk/1)
    TCCR1B = (TCCR1B & 0xF8) | 0x01;
}

// Stop timer
static void stop_timer(void) {
    // Disconnect timer (stop)
    TCCR1B = (TCCR1B & 0xF8);
}

// Play a tone of specified frequency for specified duration
void speaker_play_tone(uint16_t frequency, uint16_t duration_ms) {
    sound_playing = true;
    
    // Set the frequency
    set_frequency(frequency);
    
    // Start the timer
    start_timer();
    
    // Wait for the specified duration
    while (duration_ms--) {
        _delay_ms(1);
    }
    
    // Stop the sound
    speaker_stop();
    
    sound_playing = false;
}

// Stop any current tone
void speaker_stop(void) {
    // Disable PWM output
    set_frequency(0);
    
    // Stop the timer
    stop_timer();
    
    // Ensure speaker pin is low
    SPEAKER_PORT &= ~(1 << SPEAKER_PIN);
    
    sound_playing = false;
}

// Play a keypress beep
static void play_keypress_sound(void) {
    speaker_play_tone(NOTE_C5, TONE_SHORT);
}

// Play success jingle (unlock)
static void play_success_sound(void) {
    speaker_play_tone(NOTE_C4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_E4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_G4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_C5, TONE_MEDIUM);
}

// Play fail sound (wrong password)
static void play_fail_sound(void) {
    speaker_play_tone(NOTE_C5, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_B4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_AS4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_G4, TONE_MEDIUM);
}

// Play lock sound
static void play_lock_sound(void) {
    speaker_play_tone(NOTE_C5, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_G4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_E4, TONE_SHORT);
    _delay_ms(50);
    speaker_play_tone(NOTE_C4, TONE_MEDIUM);
}

// Play alarm sound
static void play_alarm_sound(void) {
    // Repeat alternating tones for a more urgent sound
    for (uint8_t i = 0; i < 5; i++) {
        speaker_play_tone(NOTE_G5, 100);
        _delay_ms(50);
        speaker_play_tone(NOTE_E5, 100);
        _delay_ms(50);
    }
}

// Play alert sound
static void play_alert_sound(void) {
    // Three sharp beeps
    for (uint8_t i = 0; i < 3; i++) {
        speaker_play_tone(NOTE_A5, 70);
        _delay_ms(100);
    }
}

// Play a specific predefined sound
void speaker_play_sound(SoundType sound) {
    sound_playing = true;
    
    // Configure Timer1 for speaker use
    TCCR1A = (1 << COM1B1) | (0 << COM1B0) | (1 << WGM11) | (0 << WGM10);
    TCCR1B = (1 << WGM13) | (1 << WGM12);

    switch (sound) {
        case SOUND_KEYPRESS:
            play_keypress_sound();
            break;
            
        case SOUND_SUCCESS:
            play_success_sound();
            break;
            
        case SOUND_FAIL:
            play_fail_sound();
            break;
            
        case SOUND_LOCK:
            play_lock_sound();
            break;
            
        case SOUND_ALARM:
            play_alarm_sound();
            break;
            
        case SOUND_ALERT:
            play_alert_sound();
            break;
            
        default:
            // Unknown sound type
            break;
    }
    
    // Release Timer1 for servo use
    TCCR1A = (1 << COM1A1) | (0 << COM1A0) | (1 << WGM11) | (0 << WGM10);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
    
    sound_playing = false;
}

// Check if speaker is currently playing
bool speaker_is_playing(void) {
    return sound_playing;
}