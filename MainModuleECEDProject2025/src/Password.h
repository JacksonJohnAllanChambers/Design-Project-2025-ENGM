#ifndef PASSWORD_H
#define PASSWORD_H

#include <stdint.h>
#include <stdbool.h>

// Password system states
typedef enum {
    STATE_LOCKED,            // System is locked, waiting for * to start
    STATE_ENTERING_PASSWORD, // User is entering the password
    STATE_UNLOCKED,          // System is unlocked
    STATE_CHANGING_PASSWORD, // User is entering a new password
    STATE_CONFIRM_PASSWORD   // User is confirming the new password
} PasswordState;

// EEPROM addresses for stored password
#define EEPROM_PASSWORD_VALID_ADDR 0  // Address to check if password has been set
#define EEPROM_PASSWORD_START_ADDR 1  // Starting address for password storage
#define EEPROM_PASSWORD_VALID_VAL 0xAA // Value indicating valid password in EEPROM

// Password system public methods
void password_system_init(void);
void password_system_process_key(char key);
PasswordState password_system_get_state(void);
bool password_system_is_unlocked(void);

// EEPROM functions
void password_load_from_eeprom(void);
void password_save_to_eeprom(void);// EEPROM functions
void password_load_from_eeprom(void);
void password_save_to_eeprom(void);

// LED feedback functions
void password_init_leds(void);
void password_update_leds(uint8_t digits_entered);
void password_flash_leds(uint8_t times, uint16_t delay_ms);

// LED pin definitions
#define LED_DDR  DDRC   // Port C data direction register
#define LED_PORT PORTC  // Port C data register
#define LED1_PIN 2      // PC2 (A2)
#define LED2_PIN 3      // PC3 (A3)
#define LED3_PIN 4      // PC4 (A4)
#define LED4_PIN 5      // PC5 (A5)

#endif // PASSWORD_H