#include "Trigger.h"
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <avr/pgmspace.h>
#include "USART0.h"
#include "Speaker.h"
#include "Password.h"

extern FILE *fio_0;

// Global variables
static AlarmState current_alarm_state = ALARM_STATE_NORMAL;
static uint16_t baseline_value = 512;     // Default baseline (midpoint of ADC)
static uint32_t last_check_time = 0;      // Time of last check
static uint32_t alarm_start_time = 0;     // Time when alarm was triggered
static bool alarm_sounding = false;       // Alarm is currently sounding
static bool first_reading = true;         // Flag for first reading

// Timer for tracking elapsed time (in milliseconds)
static volatile uint32_t system_time = 0;

// Function to initialize ADC for hall effect sensor
void trigger_init(void) {
    // Set ADC pin as input
    HALL_SENSOR_DDR &= ~(1 << HALL_SENSOR_PIN_NUM);
    
    // Disable digital input buffer on ADC pin to reduce power consumption
    DIDR0 |= (1 << HALL_SENSOR_PIN_NUM);
    
    // Configure ADC: AVCC reference, right adjust result, select ADC1 channel
    ADMUX = (1 << REFS0) | (0 << ADLAR) | HALL_SENSOR_PIN;
    
    // Enable ADC, set prescaler to 128 (16MHz/128 = 125KHz ADC clock)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
    
    // Initial state
    current_alarm_state = ALARM_STATE_NORMAL;
    alarm_sounding = false;
    
    fprintf_P(fio_0, PSTR("Hall effect sensor alarm initialized\n\r"));
    
    // Don't calibrate immediately - wait for a short time
    first_reading = true;
    _delay_ms(500);  // Short delay to stabilize
}

// Read the ADC value from the hall effect sensor
uint16_t read_hall_sensor(void) {
    // Select ADC channel again (in case it was changed elsewhere)
    ADMUX = (ADMUX & 0xF0) | HALL_SENSOR_PIN;
    
    // Start conversion
    ADCSRA |= (1 << ADSC);
    
    // Wait for conversion to complete
    while (ADCSRA & (1 << ADSC));
    
    // Return result (10-bit value)
    return ADC;
}

// Take multiple readings and return the average
uint16_t read_hall_sensor_average(uint8_t num_samples) {
    uint32_t sum = 0;
    
    for (uint8_t i = 0; i < num_samples; i++) {
        sum += read_hall_sensor();
        _delay_ms(5); // Smaller delay between readings
    }
    
    return (uint16_t)(sum / num_samples);
}

// Calibrate the hall effect sensor
void trigger_calibrate(void) {
    fprintf_P(fio_0, PSTR("Calibrating hall effect sensor...\n\r"));
    
    // Take several readings to establish baseline
    baseline_value = read_hall_sensor_average(ALARM_CALIBRATION_SAMPLES);
    
    // Ensure we have a valid reading
    if (baseline_value < 50 || baseline_value > 1000) {
        // If reading seems out of range, use a default middle value
        baseline_value = 512; // Default to middle of ADC range
        fprintf_P(fio_0, PSTR("Invalid reading, using default baseline\n\r"));
    }
    
    fprintf_P(fio_0, PSTR("Calibration complete. Baseline value: %u\n\r"), baseline_value);
    first_reading = false;
}

// Check if alarm should be triggered
void trigger_check(void) {
    // If this is the first reading, calibrate the sensor
    if (first_reading) {
        trigger_calibrate();
        last_check_time = system_time;
        return;
    }
    
    // Only check at specified intervals to reduce CPU usage
    if ((system_time - last_check_time) < ALARM_CHECK_INTERVAL) {
        return;
    }
    
    last_check_time = system_time;
    
    // If alarm is already triggered and sounding, check if duration elapsed
    if (current_alarm_state == ALARM_STATE_SOUNDING) {
        // Check if alarm duration has elapsed
        if ((system_time - alarm_start_time) >= ALARM_SOUND_DURATION) {
            fprintf_P(fio_0, PSTR("Alarm timeout - resetting to normal state\n\r"));
            trigger_reset();
        }
        return;
    }
    
    // Only check for new triggers if system is locked
    if (password_system_is_unlocked()) {
        return;
    }
    
    // Read current value
    uint16_t current_value = read_hall_sensor_average(ALARM_SAMPLE_COUNT);
    
    // Calculate absolute difference from baseline
    uint16_t difference;
    if (current_value > baseline_value) {
        difference = current_value - baseline_value;
    } else {
        difference = baseline_value - current_value;
    }
    
    // Print readings periodically (every ~1 second) for debugging
    static uint32_t last_print_time = 0;
    if ((system_time - last_print_time) >= 1000) {
        fprintf_P(fio_0, PSTR("Hall sensor: Value=%u, Baseline=%u, Diff=%u, Threshold=%u\n\r"), 
                current_value, baseline_value, difference, TRIGGER_THRESHOLD);
        last_print_time = system_time;
    }
    
    // Check if difference exceeds threshold
    if (difference > TRIGGER_THRESHOLD && !alarm_sounding) {
        fprintf_P(fio_0, PSTR("\n\rALARM TRIGGERED! Value: %u, Baseline: %u, Diff: %u\n\r"), 
                 current_value, baseline_value, difference);
        
        // Trigger alarm
        trigger_force_alarm();
    }
}

// Force trigger the alarm
void trigger_force_alarm(void) {
    // Prevent re-entrance while alarm is sounding
    if (alarm_sounding) {
        return;
    }
    
    alarm_sounding = true;
    fprintf_P(fio_0, PSTR("\n\r*** ALARM ACTIVATED! Unauthorized access detected! ***\n\r"));
    
    // Set alarm state
    current_alarm_state = ALARM_STATE_SOUNDING;
    alarm_start_time = system_time;
    
    // Play alarm sound
    speaker_play_sound(SOUND_ALARM);
    
    // Flash LEDs (only a few times)
    for (uint8_t i = 0; i < 3; i++) {
        // Turn all LEDs on
        LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
        _delay_ms(100);
        
        // Turn all LEDs off
        LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
        _delay_ms(100);
    }
    
    // Keep LEDs flashing (alternating pattern) after alarm sound
    LED_PORT |= (1 << LED1_PIN) | (1 << LED3_PIN);
    LED_PORT &= ~((1 << LED2_PIN) | (1 << LED4_PIN));
}

// Reset alarm to normal state
void trigger_reset(void) {
    fprintf_P(fio_0, PSTR("Alarm reset to normal state\n\r"));
    
    // Reset state
    current_alarm_state = ALARM_STATE_NORMAL;
    alarm_sounding = false;
    
    // Turn off all LEDs
    LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
    
    // Re-calibrate the sensor
    trigger_calibrate();
}

// Get current alarm state
AlarmState trigger_get_state(void) {
    return current_alarm_state;
}

// Check if alarm is currently triggered
bool trigger_is_alarmed(void) {
    return (current_alarm_state != ALARM_STATE_NORMAL);
}

// Call this function from a timer interrupt to maintain time
void trigger_update_time(void) {
    system_time++;
}
// Expose the read hall sensor function for external use
uint16_t read_hall_sensor_value(void) {
    // Take an average of a few readings for stability
    return read_hall_sensor_average(3);
}

// Expose the current baseline value
uint16_t get_hall_sensor_baseline(void) {
    return baseline_value;
}