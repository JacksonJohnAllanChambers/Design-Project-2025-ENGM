#include "Servo.h"
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <avr/pgmspace.h>
#include "USART0.h"

extern FILE *fio_0;

// Current servo state
static ServoState current_state = SERVO_STATE_LOCKED;

// Pulse widths for continuous rotation servo
#define PULSE_STOP      1500  // Stop rotation (1.5ms)
#define PULSE_CLOCKWISE 1300  // Rotate clockwise (slower than max)
#define PULSE_COUNTER   1700  // Rotate counter-clockwise (slower than max)

// Duration for rotation operations
#define LOCK_DURATION   400  // Time in ms to rotate for locking (increased)
#define UNLOCK_DURATION 400  // Time in ms to rotate for unlocking (increased)

// Function prototypes (to avoid implicit declaration warnings)
void servo_set_pulse(uint16_t pulse_us);
void servo_rotate(uint16_t pulse_us, uint16_t duration_ms);

// Set a specific pulse width (in microseconds)
void servo_set_pulse(uint16_t pulse_us) {
    // Convert microseconds to timer value
    // Timer value = (pulse_us / 1000000) * (F_CPU / prescaler)
    uint16_t timer_value = (pulse_us * (F_CPU / 1000000)) / 8;
    
    // Set the PWM duty cycle
    OCR1A = timer_value;
    
    fprintf_P(fio_0, PSTR("Set servo pulse to %u us (OCR1A = %u)\n\r"), 
              pulse_us, timer_value);
}

// Function to initialize servo control using Timer1 PWM
void servo_init(void) {
    // Set servo pin as output
    SERVO_DDR |= (1 << SERVO_PIN);
    
    // Configure Timer1 for PWM
    // Fast PWM mode, TOP = ICR1
    TCCR1A = (1 << COM1A1) | (0 << COM1A0) | (1 << WGM11) | (0 << WGM10);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);  // Prescaler 8
    
    // Set PWM period to 20ms (50Hz)
    // F_CPU / (prescaler * 50Hz) - 1
    ICR1 = (F_CPU / (8 * 50)) - 1;
    
    // Stop servo initially
    servo_set_pulse(PULSE_STOP);
    
    // Set initial state
    current_state = SERVO_STATE_LOCKED;
    
    fprintf_P(fio_0, PSTR("Servo initialized and stopped\n\r"));
}

// Rotate the servo for a specified duration then stop
void servo_rotate(uint16_t pulse_us, uint16_t duration_ms) {
    fprintf_P(fio_0, PSTR("Rotating servo with pulse %u us for %u ms\n\r"), 
              pulse_us, duration_ms);
    
    // Set the pulse width to start rotation
    servo_set_pulse(pulse_us);
    
    // Wait for the specified duration
    for (uint16_t i = 0; i < duration_ms; i += 10) {
        _delay_ms(10);
    }
    
    // Stop the rotation
    servo_set_pulse(PULSE_STOP);
    fprintf_P(fio_0, PSTR("Rotation complete, servo stopped\n\r"));
}

// Lock the door (rotate clockwise)
void servo_lock(void) {
    fprintf_P(fio_0, PSTR("Called servo_lock(), current state: %s\n\r"), 
              (current_state == SERVO_STATE_LOCKED) ? "LOCKED" : "UNLOCKED");
    
    // Only lock if currently unlocked
    if (current_state == SERVO_STATE_UNLOCKED) {
        fprintf_P(fio_0, PSTR("Locking door...\n\r"));
        
        // Rotate clockwise to lock
        servo_rotate(PULSE_COUNTER, LOCK_DURATION);
        
        // Update state
        current_state = SERVO_STATE_LOCKED;
        
        fprintf_P(fio_0, PSTR("Door locked.\n\r"));
    } else {
        fprintf_P(fio_0, PSTR("Door already locked.\n\r"));
    }
}

// Unlock the door (rotate counter-clockwise)
void servo_unlock(void) {
    fprintf_P(fio_0, PSTR("Called servo_unlock(), current state: %s\n\r"), 
              (current_state == SERVO_STATE_LOCKED) ? "LOCKED" : "UNLOCKED");
    
    // Only unlock if currently locked
    if (current_state == SERVO_STATE_LOCKED) {
        fprintf_P(fio_0, PSTR("Unlocking door...\n\r"));
        
        // Rotate counter-clockwise to unlock
        servo_rotate(PULSE_CLOCKWISE, UNLOCK_DURATION);
        
        // Update state
        current_state = SERVO_STATE_UNLOCKED;
        
        fprintf_P(fio_0, PSTR("Door unlocked.\n\r"));
    } else {
        fprintf_P(fio_0, PSTR("Door already unlocked.\n\r"));
    }
}

// Force unlock the door (regardless of current state)
void servo_force_unlock(void) {
    fprintf_P(fio_0, PSTR("Force unlocking door...\n\r"));
    
    // Rotate counter-clockwise to unlock
    servo_rotate(PULSE_CLOCKWISE, UNLOCK_DURATION);
    
    // Update state
    current_state = SERVO_STATE_UNLOCKED;
    
    fprintf_P(fio_0, PSTR("Door unlocked.\n\r"));
}

// Force lock the door (regardless of current state)
void servo_force_lock(void) {
    fprintf_P(fio_0, PSTR("Force locking door...\n\r"));
    
    // Rotate clockwise to lock
    servo_rotate(PULSE_COUNTER, LOCK_DURATION);
    
    // Update state
    current_state = SERVO_STATE_LOCKED;
    
    fprintf_P(fio_0, PSTR("Door locked.\n\r"));
}

// Test function for continuous rotation servo
void servo_test(void) {
    fprintf_P(fio_0, PSTR("Continuous rotation servo test\n\r"));
    
    // Test neutral position first
    fprintf_P(fio_0, PSTR("Testing neutral position (stop - 1500us)\n\r"));
    servo_set_pulse(PULSE_STOP);
    _delay_ms(2000);
    
    // Test clockwise rotation (slow)
    fprintf_P(fio_0, PSTR("Slow clockwise rotation (1400us)\n\r"));
    servo_rotate(1400, 1000);
    _delay_ms(500);
    
    // Test clockwise rotation (medium)
    fprintf_P(fio_0, PSTR("Medium clockwise rotation (1300us)\n\r"));
    servo_rotate(1300, 1000);
    _delay_ms(500);
    
    // Test clockwise rotation (fast)
    fprintf_P(fio_0, PSTR("Fast clockwise rotation (1200us)\n\r"));
    servo_rotate(1200, 1000);
    _delay_ms(500);
    
    // Test counter-clockwise rotation (slow)
    fprintf_P(fio_0, PSTR("Slow counter-clockwise rotation (1600us)\n\r"));
    servo_rotate(1600, 1000);
    _delay_ms(500);
    
    // Test counter-clockwise rotation (medium)
    fprintf_P(fio_0, PSTR("Medium counter-clockwise rotation (1700us)\n\r"));
    servo_rotate(1700, 1000);
    _delay_ms(500);
    
    // Test counter-clockwise rotation (fast)
    fprintf_P(fio_0, PSTR("Fast counter-clockwise rotation (1800us)\n\r"));
    servo_rotate(1800, 1000);
    _delay_ms(500);
    
    // Test the lock/unlock functions directly
    fprintf_P(fio_0, PSTR("Testing force lock function\n\r"));
    servo_force_lock();
    _delay_ms(1000);
    
    fprintf_P(fio_0, PSTR("Testing force unlock function\n\r"));
    servo_force_unlock();
    _delay_ms(1000);
    
    fprintf_P(fio_0, PSTR("Servo test complete - stopped\n\r"));
}

// Get current servo state
ServoState servo_get_state(void) {
    return current_state;
}

// Check if servo is in locked position
bool servo_is_locked(void) {
    return (current_state == SERVO_STATE_LOCKED);
}

// Check if servo is in unlocked position
bool servo_is_unlocked(void) {
    return (current_state == SERVO_STATE_UNLOCKED);
}