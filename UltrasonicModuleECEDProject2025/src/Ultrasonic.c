#include "Ultrasonic.h"
#include <util/delay.h>
#include <stdlib.h>

/**
 * Initialize the ultrasonic sensor
 */
void ultrasonic_init(void) {
    // Set pin directions
    DDRD |= (1 << TRIG_PIN);    // Trigger as output
    DDRD &= ~(1 << ECHO_PIN);   // Echo as input
}

/**
 * Measure distance once using the ultrasonic sensor
 * @return Distance in centimeters, 0 if error/timeout
 */
uint16_t ultrasonic_measure(void) {
    uint16_t duration;
    
    // Trigger pulse - send 10µs pulse
    PORTD &= ~(1 << TRIG_PIN);  // Ensure trigger is low first
    _delay_us(2);
    PORTD |= (1 << TRIG_PIN);
    _delay_us(10);
    PORTD &= ~(1 << TRIG_PIN);
    
    // Wait for echo to start (with timeout)
    uint16_t timeout = 0;
    while (!(PIND & (1 << ECHO_PIN))) {
        _delay_us(1);
        if (++timeout > 5000) return 0;  // Timeout if no echo (approx 5ms)
    }
    
    // Measure echo duration
    duration = 0;
    while (PIND & (1 << ECHO_PIN)) {
        _delay_us(1);
        duration++;
        if (duration > 23200) break;  // Timeout after 4m (speed of sound limitation)
    }
    
    // Convert to cm (duration / 58)
    // Speed of sound is ~343m/s, so round trip is 58µs/cm
    return duration / 58;
}

/**
 * Get averaged distance reading over multiple samples
 * @return Average distance in centimeters, 0 if all readings failed
 */
uint16_t ultrasonic_get_distance(void) {
    uint32_t sum = 0;
    uint8_t valid_samples = 0;
    
    for (uint8_t i = 0; i < SAMPLES; i++) {
        uint16_t distance = ultrasonic_measure();
        if (distance > 0) {
            sum += distance;
            valid_samples++;
        }
        _delay_ms(10);  // Brief delay between samples
    }
    
    // Only return average if we got at least one valid reading
    return (valid_samples > 0) ? (sum / valid_samples) : 0;
}