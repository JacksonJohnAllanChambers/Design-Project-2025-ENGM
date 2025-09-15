#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <stdio.h>
#include <util/delay.h>
#include <stdbool.h>

#include "USART0.h"
#include "Keypad.h"
#include "Password.h"
#include "Speaker.h"
#include "Servo.h"
#include "Trigger.h"

FILE *fio_0 = &usart0_Stream;

// Timer0 overflow interrupt for system time tracking
ISR(TIMER0_COMPA_vect) {
    trigger_update_time();
}

void setup() {
    // Initialize UART
    init_uart0(103);
    fprintf_P(fio_0, PSTR("System Booted, built %s on %s\n\r"), __TIME__, __DATE__);

    // Set up Timer0 for 1ms system timer
    // CTC mode, 64 prescaler
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A = 249;  // 16MHz / 64 / 250 = 1ms
    TIMSK0 = (1 << OCIE0A);  // Enable compare match interrupt
    
    // Enable global interrupts
    sei();

    // Initialize speaker
    speaker_init();
    speaker_play_sound(SOUND_ALERT);  // Play startup sound
    
    // Initialize keypad
    keypad_init();

    // Initialize servo (starts in locked position)
    servo_init();

    // Initialize hall effect sensor and alarm system
    trigger_init();
    
    // Initialize password system
    password_system_init();

    fprintf_P(fio_0, PSTR("System initialization complete\n\r"));
}

void loop() {
    // Main application loop
    static uint32_t last_sensor_display_time = 0;
    static uint32_t system_time = 0;
    static uint8_t sensor_display_count = 0;
    while(1) {
        // Check for keypad input
        system_time++;
        char key = keypad_get_new_key();
        
        // Process key in password system
        if (key) {
            // Play key press sound
            speaker_play_sound(SOUND_KEYPRESS);
            password_system_process_key(key);

            // Reset alarm if system becomes unlocked
            if (password_system_is_unlocked() && trigger_is_alarmed()) {
                trigger_reset();
                fprintf_P(fio_0, PSTR("Alarm cleared by valid authentication\n\r"));
            }
        }
        
        // Track previous unlock state to detect changes
        static bool was_unlocked = false;
        bool is_unlocked = password_system_is_unlocked();
        
        // Check if unlocked state changed
        if (is_unlocked != was_unlocked) {
            if (is_unlocked) {
                // System just unlocked - unlock the door
                fprintf_P(fio_0, PSTR("System unlocked - opening door\n\r"));
                servo_force_unlock();
            } else {
                // System just locked - lock the door
                fprintf_P(fio_0, PSTR("System locked - closing door\n\r"));
                servo_force_lock();

                // Re-calibrate the alarm sensor when system is locked
                trigger_calibrate();

                // Reset sensor display timer when system is locked
                last_sensor_display_time = system_time;
            }
            was_unlocked = is_unlocked;
        }

        // Display hall sensor readings periodically when system is locked
        if (!is_unlocked && ((system_time - last_sensor_display_time) >= 3000)) {
            // Get current sensor reading
            uint16_t current_value = read_hall_sensor_value();
            uint16_t baseline = get_hall_sensor_baseline();
            int16_t difference = current_value - baseline;
            
            // Display sensor reading
            fprintf_P(fio_0, PSTR("Hall sensor: Current=%4d, Baseline=%4d, Difference=%4d\n\r"), 
                    current_value, baseline, difference);

            // Increment the display counter
            sensor_display_count++;
            
            // Check if it's time to recalibrate (every 10 displays)
            if (sensor_display_count >= 10) {
                fprintf_P(fio_0, PSTR(" - Recalibrating\n\r"));
                trigger_calibrate();
                sensor_display_count = 0;  // Reset counter
            } else {
            }

            // Update the display timer
            last_sensor_display_time = system_time;
        }
        
        // Check hall effect sensor for alarm conditions
        trigger_check();

        // If system is unlocked, you can add other functionality here
        if (is_unlocked) {
            // Additional unlocked system behavior can go here
        }
        
        _delay_ms(10); // Small delay to reduce CPU usage
    }
}

int main(void) {
    setup();
    loop();
    return 0;
}