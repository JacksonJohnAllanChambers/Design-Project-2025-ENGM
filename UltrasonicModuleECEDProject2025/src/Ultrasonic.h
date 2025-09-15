#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <avr/io.h>
#include <stdint.h>

// Pin definitions
#define TRIG_PIN    PD2    // Ultrasonic trigger pin
#define ECHO_PIN    PD3    // Ultrasonic echo pin

// Constants for averaging samples
#define SAMPLES     5       // Number of samples for averaging

/**
 * Initialize the ultrasonic sensor
 * Sets up pin configurations
 */
void ultrasonic_init(void);

/**
 * Measure distance once using the ultrasonic sensor
 * @return Distance in centimeters, 0 if error/timeout
 */
uint16_t ultrasonic_measure(void);

/**
 * Get averaged distance reading over multiple samples
 * More reliable than a single measurement
 * @return Average distance in centimeters, 0 if all readings failed
 */
uint16_t ultrasonic_get_distance(void);

#endif // ULTRASONIC_H