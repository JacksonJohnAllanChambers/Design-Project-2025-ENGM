#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>
#include <stdbool.h>

// Servo pin definitions
#define SERVO_PIN 1        // PB1 = Arduino D9
#define SERVO_PORT PORTB
#define SERVO_DDR DDRB

// Servo state tracking
typedef enum {
    SERVO_STATE_LOCKED,    // Servo in locked position
    SERVO_STATE_UNLOCKED   // Servo in unlocked position
} ServoState;

// Initialize servo control
void servo_init(void);

// Test the servo
void servo_test(void);

// Lock the door
void servo_lock(void);

// Unlock the door
void servo_unlock(void);

// Force lock/unlock regardless of current state (for testing)
void servo_force_lock(void);
void servo_force_unlock(void);

// Get current servo state
ServoState servo_get_state(void);

// Check if servo is in locked position
bool servo_is_locked(void);

// Check if servo is in unlocked position
bool servo_is_unlocked(void);

#endif // SERVO_H