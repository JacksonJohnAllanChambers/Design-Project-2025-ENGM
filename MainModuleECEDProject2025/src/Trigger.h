#ifndef TRIGGER_H
#define TRIGGER_H

#include <stdint.h>
#include <stdbool.h>

// ADC pin definition
#define HALL_SENSOR_PIN 1      // A1 = PC1 = ADC1
#define HALL_SENSOR_PORT PORTC
#define HALL_SENSOR_DDR DDRC
#define HALL_SENSOR_PIN_NUM 1  // PC1

// Alarm system states
typedef enum {
    ALARM_STATE_NORMAL,    // System is normal, no alarm
    ALARM_STATE_TRIGGERED, // Alarm has been triggered
    ALARM_STATE_SOUNDING   // Alarm is actively sounding
} AlarmState;

// Threshold values for detection
#define TRIGGER_THRESHOLD 60    // Minimum change to trigger alarm (increased)
#define ALARM_SAMPLE_COUNT 5        // Number of samples to average (reduced)
#define ALARM_CHECK_INTERVAL 500    // Time between checks in ms (increased)
#define ALARM_SOUND_DURATION 5000   // Alarm sound duration in ms (5 seconds)
#define ALARM_CALIBRATION_SAMPLES 10 // Number of samples for initial calibration

// Initialize the hall effect sensor and alarm system
void trigger_init(void);

// Check if alarm should be triggered (call this regularly)
void trigger_check(void);

// Force trigger the alarm (for testing)
void trigger_force_alarm(void);

// Reset alarm to normal state
void trigger_reset(void);

// Get current alarm state
AlarmState trigger_get_state(void);

// Check if alarm is currently triggered
bool trigger_is_alarmed(void);

// Calibrate the alarm sensor
void trigger_calibrate(void);

// Update system time (called from timer interrupt)
void trigger_update_time(void);

// Get current hall sensor reading
uint16_t read_hall_sensor_value(void);

// Get the current baseline value
uint16_t get_hall_sensor_baseline(void);

#endif // TRIGGER_H