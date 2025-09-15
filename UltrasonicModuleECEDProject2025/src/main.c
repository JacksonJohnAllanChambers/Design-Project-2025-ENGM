#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdlib.h>  // For abs() function
#include <stdio.h>
#include <math.h>
#include "USART0.h"   // Include the USART0 header
#include "Ultrasonic.h"

// Create file pointer for printf functionality
FILE *fio_0 = &usart0_Stream;

// Pin definitions (non-ultrasonic pins only)
#define ALERT_PIN   PD7    // First motion alert output pin (regular DC output now)
#define ALERT_PIN2  PD6    // Second motion alert output pin
#define CAL_BTN     PD4    // Calibration button pin

// Constants
#define THRESHOLD_CM 5      // Motion detection threshold in cm
#define ALERT_DURATION 10000 // Alert duration in milliseconds (10 seconds)

// Global variables
volatile uint16_t expected_distance = 0;
volatile uint8_t calibrate_flag = 0;
volatile uint32_t timer_count = 0;

// Timer0 overflow interrupt
ISR(TIMER0_OVF_vect) {
    timer_count++;
}

// Button interrupt handler
ISR(INT0_vect) {
    static uint32_t last_interrupt_time = 0;
    uint32_t interrupt_time = timer_count;
    
    // Debounce - ignore interrupts within 200ms
    if (interrupt_time - last_interrupt_time > 200) {
        calibrate_flag = 1;
    }
    last_interrupt_time = interrupt_time;
}

/**
 * Initialize hardware peripherals
 * Sets up pins, timers, and other hardware components
 */
void init_hardware(void) {
    // Initialize ultrasonic sensor
    ultrasonic_init();
    
    // Set pin directions for other pins
    DDRD |= (1 << ALERT_PIN);   // First alert pin as output (PD7)
    DDRD |= (1 << ALERT_PIN2);  // Second alert pin as output (PD6)
    DDRD &= ~(1 << CAL_BTN);    // Button as input
    
    // Initially ensure alert pins are low
    PORTD &= ~(1 << ALERT_PIN);
    PORTD &= ~(1 << ALERT_PIN2);
    
    // Configure Timer2 for 1kHz square wave on PD7 (if PD7 is OC2A)
    // Check your specific AVR datasheet to confirm PD7 corresponds to OC2A
    TCCR2A = 0;  // Reset Timer2 control register A
    TCCR2B = 0;  // Reset Timer2 control register B
    TCNT2 = 0;   // Reset Timer2 counter value
    
    // Configure Timer2 for CTC mode (Clear Timer on Compare Match)
    TCCR2A |= (1 << WGM21);     // CTC mode
    // Leave COM2A bits at 0 initially (disconnected from output pin)
    
    // Calculate the value for 1kHz frequency:
    // F_CPU = 16MHz, Prescaler = 64, Desired freq = 1kHz
    // OCR2A = (F_CPU / (2 * prescaler * desired_freq)) - 1
    OCR2A = 124;  // For 1kHz: 16MHz / (2 * 64 * 1000Hz) - 1 = 124
    
    // Set prescaler to 64 (CS22=1, CS21=0, CS20=0)
    TCCR2B |= (1 << CS22);
    
    // Configure external interrupt for button
    EICRA |= (1 << ISC01);                  // Falling edge
    EIMSK |= (1 << INT0);                   // Enable INT0
    
    // Configure Timer0 with prescaler for better timing
    TCCR0B |= (1 << CS02) | (1 << CS00);    // 1024 prescaler (F_CPU/1024)
    TIMSK0 |= (1 << TOIE0);                 // Enable overflow interrupt
    
    // Init UART at 9600 baud (value 103 for 16MHz clock)
    init_uart0(103);
    
    // Enable global interrupts
    sei();
}

// Update init_system to use init_hardware
void init_system(void) {
    // Initialize all hardware peripherals
    init_hardware();
    
    // Add any additional system initialization if needed
    // ...
}

int main(void) {
    uint16_t current_distance;
    uint8_t motion_detected = 0;
    uint32_t alert_start_time = 0;
    
    init_system();
    
    // Add delay for serial stability
    _delay_ms(500);
    
    // Send startup messages using fprintf_P with PSTR for flash storage
    fprintf_P(fio_0, PSTR("Ultrasonic Motion Detector\r\n"));
    fprintf_P(fio_0, PSTR("-------------------------\r\n"));
    fprintf_P(fio_0, PSTR("System initialized at %s on %s\r\n"), __TIME__, __DATE__);
    
    // Initial calibration
    expected_distance = ultrasonic_get_distance();
    fprintf_P(fio_0, PSTR("Initial calibration: %u cm\r\n"), expected_distance);
    
    while (1) {
        // Check for calibration request
        if (calibrate_flag) {
            expected_distance = ultrasonic_get_distance();
            fprintf_P(fio_0, PSTR("RECALIBRATED: %u cm\r\n"), expected_distance);
            calibrate_flag = 0;
        }
        
        // Measure current distance
        current_distance = ultrasonic_get_distance();
        
        // Report distance periodically
        static uint8_t report_counter = 0;
        if (++report_counter >= 5) {
            fprintf_P(fio_0, PSTR("Distance: %u cm (Baseline: %u cm)\r\n"), 
                current_distance, expected_distance);
            report_counter = 0;
        }
        
        // Check for motion
        if (current_distance > 0 && abs(current_distance - expected_distance) > THRESHOLD_CM) {
            // Motion detected
            
            // Only report motion detection when state changes
            if (!motion_detected) {
                motion_detected = 1;
                alert_start_time = timer_count;
                
                // Start the square wave output by connecting PD7 to Timer2's output
                // Toggle OC2A on Compare Match
                TCCR2A |= (1 << COM2A0);
                
                // Keep PD6 as a regular high output
                PORTD |= (1 << ALERT_PIN2);
                
                fprintf_P(fio_0, PSTR("MOTION DETECTED! Distance: %u cm (Difference: %d cm)\r\n"), 
                    current_distance, abs(current_distance - expected_distance));
            }
        } else if (motion_detected) {
            // No motion detected, check if alert duration has passed
            if ((timer_count - alert_start_time) >= 610) {
                // Clear motion detected state
                motion_detected = 0;
                
                // Stop the square wave output by disconnecting OC2A
                TCCR2A &= ~((1 << COM2A0) | (1 << COM2A1));
                
                // Ensure pins are low
                PORTD &= ~(1 << ALERT_PIN);  // Turn off first alert pin
                PORTD &= ~(1 << ALERT_PIN2); // Turn off second alert pin
                
                fprintf_P(fio_0, PSTR("Motion cleared\r\n"));
            }
        }
        
        _delay_ms(100);  // Sample rate limit
    }
    
    return 0;
}