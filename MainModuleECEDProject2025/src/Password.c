#include "Password.h"
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h> 
#include "USART0.h"
#include "Speaker.h"

extern FILE *fio_0;

// Password system variables
#define PASSWORD_SIZE 4
static char correct_password[PASSWORD_SIZE] = {'1', '2', '3', '4'}; // Default password
static char entered_password[PASSWORD_SIZE + 1]; // +1 for null terminator
static char new_password[PASSWORD_SIZE + 1];     // For storing new password
static uint8_t password_index = 0;
static uint8_t new_password_index = 0;

// Current system state
static PasswordState current_state = STATE_LOCKED;

// Read password from EEPROM
void password_load_from_eeprom(void) {
    // Check if valid password exists in EEPROM
    uint8_t valid_flag = eeprom_read_byte((uint8_t*)EEPROM_PASSWORD_VALID_ADDR);
    
    if (valid_flag == EEPROM_PASSWORD_VALID_VAL) {
        // Valid password exists, read it
        for(uint8_t i = 0; i < PASSWORD_SIZE; i++) {
            correct_password[i] = eeprom_read_byte((uint8_t*)(EEPROM_PASSWORD_START_ADDR + i));
        }
        fprintf_P(fio_0, PSTR("Loaded password from EEPROM\n\r"));
    } else {
        fprintf_P(fio_0, PSTR("Using default password\n\r"));
        // No valid password in EEPROM, save the default
        password_save_to_eeprom();
    }
}

// Save password to EEPROM
void password_save_to_eeprom(void) {
    // Write the password to EEPROM
    for(uint8_t i = 0; i < PASSWORD_SIZE; i++) {
        eeprom_write_byte((uint8_t*)(EEPROM_PASSWORD_START_ADDR + i), correct_password[i]);
    }
    
    // Set the valid password flag
    eeprom_write_byte((uint8_t*)EEPROM_PASSWORD_VALID_ADDR, EEPROM_PASSWORD_VALID_VAL);
    
    fprintf_P(fio_0, PSTR("Password saved to EEPROM\n\r"));
}
// Initialize LEDs
void password_init_leds(void) {
    // Set LED pins as outputs
    LED_DDR |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
    
    // Start with all LEDs off
    LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
}

// Set LEDs based on how many digits have been entered
void password_update_leds(uint8_t digits_entered) {
    // Clear all LEDs first
    LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
    
    // Turn on LEDs based on digits entered
    if (digits_entered >= 1) LED_PORT |= (1 << LED1_PIN);
    if (digits_entered >= 2) LED_PORT |= (1 << LED2_PIN);
    if (digits_entered >= 3) LED_PORT |= (1 << LED3_PIN);
    if (digits_entered >= 4) LED_PORT |= (1 << LED4_PIN);
}

// Flash all LEDs a number of times
void password_flash_leds(uint8_t times, uint16_t delay_ms) {
    for (uint8_t i = 0; i < times; i++) {
        // Turn all LEDs on
        LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
        
        // Wait
        for (uint16_t j = 0; j < delay_ms; j++) {
            _delay_ms(1);
        }
        
        // Turn all LEDs off
        LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
        
        // Wait between flashes
        if (i < times - 1) {
            for (uint16_t j = 0; j < delay_ms; j++) {
                _delay_ms(1);
            }
        }
    }
}

// Function to verify the entered password
static bool verify_password(void) {
    for (uint8_t i = 0; i < PASSWORD_SIZE; i++) {
        if (entered_password[i] != correct_password[i]) {
            return false;
        }
    }
    return true;
}

// Reset the password entry
static void reset_password_entry(void) {
    password_index = 0;
    password_update_leds(0);
}

// Initialize the password system
void password_system_init(void) {
    // Initialize the LED pins
    password_init_leds();
    
    // Load password from EEPROM
    password_load_from_eeprom();

    // Signal initialization complete with 2 flashes
    password_flash_leds(2, 200);
    
    // Start in locked state
    current_state = STATE_LOCKED;
    reset_password_entry();
    
    // Initial user message
    fprintf_P(fio_0, PSTR("Password Protected System\n\r"));
    fprintf_P(fio_0, PSTR("Press 0 to start entering password\n\r")); // Changed from * to 0
}

// Get the current password system state
PasswordState password_system_get_state(void) {
    return current_state;
}

// Check if the system is unlocked
bool password_system_is_unlocked(void) {
    return (current_state == STATE_UNLOCKED);
}

// Process a keypress in the password system
void password_system_process_key(char key) {
    if (!key) return;  // No key pressed
    
    // Process the key based on current state
    switch(current_state) {
        case STATE_LOCKED:
            if (key == '0') {  // Changed from '*' to '0'
                // Start password entry
                current_state = STATE_ENTERING_PASSWORD;
                reset_password_entry();
                fprintf_P(fio_0, PSTR("Enter 4-digit password:\n\r"));
                speaker_play_sound(SOUND_ALERT);
                password_flash_leds(3, 100); // Signal password entry mode
            }
            break;
            
        case STATE_ENTERING_PASSWORD:
            if (key == '#') {
                // Reset password entry
                reset_password_entry();
                fprintf_P(fio_0, PSTR("Password entry reset\n\r"));
                speaker_play_sound(SOUND_ALERT);
            } else if (key == '*') {
                // Ignore * during password entry
            } else if (password_index < PASSWORD_SIZE) {
                // Store the digit
                entered_password[password_index++] = key;
                entered_password[password_index] = '\0'; // Null terminate
                
                // Update LEDs to show progress
                password_update_leds(password_index);
                
                fprintf_P(fio_0, PSTR("*"));  // Print * for privacy
                
                // Check if we've collected the full password
                if (password_index == PASSWORD_SIZE) {
                    // Verify password
                    if (verify_password()) {
                        current_state = STATE_UNLOCKED;
                        fprintf_P(fio_0, PSTR("\n\rCORRECT PASSWORD - SYSTEM UNLOCKED\n\r"));
                        
                        // Success pattern: rapid flashing
                        speaker_play_sound(SOUND_SUCCESS);
                        password_flash_leds(5, 100);
                        
                        // Keep LEDs on to show unlocked state
                        LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
                        
                        // Display menu
                        fprintf_P(fio_0, PSTR("\n\rOptions:\n\r"));
                        fprintf_P(fio_0, PSTR("1 - View secret information\n\r"));
                        fprintf_P(fio_0, PSTR("2 - Change password\n\r"));
                        fprintf_P(fio_0, PSTR("# - Lock system\n\r"));
                    } else {
                        // Incorrect password
                        fprintf_P(fio_0, PSTR("\n\rINCORRECT PASSWORD\n\r"));
                        
                        // Error pattern: slower flashing
                        speaker_play_sound(SOUND_FAIL);
                        password_flash_leds(3, 300);
                        
                        // Reset to locked state
                        current_state = STATE_LOCKED;
                        fprintf_P(fio_0, PSTR("Press * to try again\n\r"));
                    }
                }
            }
            break;
            
        case STATE_UNLOCKED:
            if (key == '1') {
                // View secret info
                fprintf_P(fio_0, PSTR("Secret information:\n\r"));
                fprintf_P(fio_0, PSTR("The cake is a lie\n\r"));
            } else if (key == '2') {
                // Change password
                current_state = STATE_CHANGING_PASSWORD;
                new_password_index = 0;
                reset_password_entry(); // Turn off LEDs
                fprintf_P(fio_0, PSTR("Enter new 4-digit password:\n\r"));
            } else if (key == '#') {
                // Lock system
                current_state = STATE_LOCKED;

                speaker_play_sound(SOUND_LOCK);
                // Turn off all LEDs
                LED_PORT &= ~((1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN));
                
                fprintf_P(fio_0, PSTR("System locked. Press * to unlock.\n\r"));
            }
            break;
            
        case STATE_CHANGING_PASSWORD:
            if (key == '#') {
                // Cancel password change
                current_state = STATE_UNLOCKED;
                speaker_play_sound(SOUND_ALERT);
                // Turn all LEDs on to show unlocked state
                LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
                
                fprintf_P(fio_0, PSTR("Password change cancelled\n\r"));
                
                // Display menu again
                fprintf_P(fio_0, PSTR("\n\rOptions:\n\r"));
                fprintf_P(fio_0, PSTR("1 - View secret information\n\r"));
                fprintf_P(fio_0, PSTR("2 - Change password\n\r"));
                fprintf_P(fio_0, PSTR("# - Lock system\n\r"));
            } else if (key == '*') {
                // Ignore * during password change
            } else if (new_password_index < PASSWORD_SIZE) {
                // Store the digit
                new_password[new_password_index++] = key;
                new_password[new_password_index] = '\0'; // Null terminate
                
                // Update LEDs to show progress
                password_update_leds(new_password_index);
                
                fprintf_P(fio_0, PSTR("*"));  // Print * for privacy
                
                // Check if we've collected the full new password
                if (new_password_index == PASSWORD_SIZE) {
                    // Move to confirmation state
                    current_state = STATE_CONFIRM_PASSWORD;
                    password_index = 0;  // Reset for confirmation
                    speaker_play_sound(SOUND_ALERT);
                    // Flash LEDs to indicate confirmation needed
                    password_flash_leds(2, 200);
                    password_update_leds(0);  // Reset LEDs for confirmation
                    
                    fprintf_P(fio_0, PSTR("\n\rConfirm new password:\n\r"));
                }
            }
            break;
            
        case STATE_CONFIRM_PASSWORD:
            if (key == '#') {
                // Cancel password change
                current_state = STATE_UNLOCKED;
                
                // Turn all LEDs on to show unlocked state
                LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
                
                fprintf_P(fio_0, PSTR("Password change cancelled\n\r"));
                
                // Display menu again
                fprintf_P(fio_0, PSTR("\n\rOptions:\n\r"));
                fprintf_P(fio_0, PSTR("1 - View secret information\n\r"));
                fprintf_P(fio_0, PSTR("2 - Change password\n\r"));
                fprintf_P(fio_0, PSTR("# - Lock system\n\r"));
            } else if (key == '*') {
                // Ignore * during confirmation
            } else if (password_index < PASSWORD_SIZE) {
                // Store the confirmation digit
                entered_password[password_index++] = key;
                entered_password[password_index] = '\0'; // Null terminate
                
                // Update LEDs to show progress
                password_update_leds(password_index);
                
                fprintf_P(fio_0, PSTR("*"));  // Print * for privacy
                
                // Check if we've collected the full confirmation
                if (password_index == PASSWORD_SIZE) {
                    // Compare new password with confirmation
                    bool match = true;
                    for (uint8_t i = 0; i < PASSWORD_SIZE; i++) {
                        if (new_password[i] != entered_password[i]) {
                            match = false;
                            break;
                        }
                    }
                    
                    if (match) {
                        // Update the password
                        for (uint8_t i = 0; i < PASSWORD_SIZE; i++) {
                            correct_password[i] = new_password[i];
                        }

                        password_save_to_eeprom();

                        speaker_play_sound(SOUND_SUCCESS);

                        fprintf_P(fio_0, PSTR("\n\rPassword changed successfully!\n\r"));
                        
                        // Success pattern
                        password_flash_leds(5, 100);
                        
                        // Return to unlocked state
                        current_state = STATE_UNLOCKED;
                        
                        // Turn all LEDs on to show unlocked state
                        LED_PORT |= (1 << LED1_PIN) | (1 << LED2_PIN) | (1 << LED3_PIN) | (1 << LED4_PIN);
                        
                        // Display menu again
                        fprintf_P(fio_0, PSTR("\n\rOptions:\n\r"));
                        fprintf_P(fio_0, PSTR("1 - View secret information\n\r"));
                        fprintf_P(fio_0, PSTR("2 - Change password\n\r"));
                        fprintf_P(fio_0, PSTR("# - Lock system\n\r"));
                    } else {
                        // Passwords don't match
                        fprintf_P(fio_0, PSTR("\n\rPasswords don't match. Try again.\n\r"));
                        
                        speaker_play_sound(SOUND_FAIL);
                        // Error pattern
                        password_flash_leds(3, 300);
                        
                        // Return to password change state
                        current_state = STATE_CHANGING_PASSWORD;
                        new_password_index = 0;
                        reset_password_entry();
                        fprintf_P(fio_0, PSTR("Enter new 4-digit password:\n\r"));
                    }
                }
            }
            break;
    }
}