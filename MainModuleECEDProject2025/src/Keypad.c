#include "Keypad.h"
#include <util/delay.h>

// Keypad button mapping
static const char keypad_buttons[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}
};

// Set the specified row low and all others high
static void set_row_low(unsigned int row) {
    // First set all rows high
    PORTD |= (1<<ROW1_PIN) | (1<<ROW2_PIN) | (1<<ROW3_PIN) | (1<<ROW4_PIN);
    
    // Then set only the selected row low
    switch(row) {
        case 0: PORTD &= ~(1<<ROW1_PIN); break;
        case 1: PORTD &= ~(1<<ROW2_PIN); break;
        case 2: PORTD &= ~(1<<ROW3_PIN); break;
        case 3: PORTD &= ~(1<<ROW4_PIN); break;
    }
}

// Check which column is pressed (if any)
static int get_col_pressed(void) {
    // Check if column 1 is low
    if ((PIND & (1<<COL1_PIN)) == 0) {
        return 1;
    }
    
    // Check if column 2 is low
    if ((PIND & (1<<COL2_PIN)) == 0) {
        return 2;
    }
    
    // Check if column 3 is low
    if ((PINB & (1<<COL3_PIN)) == 0) {
        return 3;
    }
    
    // No column detected
    return 0;
}

// Initialize keypad hardware
void keypad_init(void) {
    // Set row pins as outputs
    DDRD |= (1<<ROW1_PIN) | (1<<ROW2_PIN) | (1<<ROW3_PIN) | (1<<ROW4_PIN);
    
    // Set column pins as inputs with pull-ups
    DDRD &= ~((1<<COL1_PIN) | (1<<COL2_PIN));
    DDRB &= ~(1<<COL3_PIN);
    
    // Enable pull-up resistors on column pins
    PORTD |= (1<<COL1_PIN) | (1<<COL2_PIN);
    PORTB |= (1<<COL3_PIN);
}

// Get the currently pressed key (if any)
char keypad_get_key(void) {
    // Scan each row
    for (int row = 0; row < KEYPAD_ROWS; row++) {
        // Set the current row low
        set_row_low(row);
        
        // Small delay for signal stabilization
        _delay_ms(5);
        
        // Check if any column is pressed
        int col = get_col_pressed();
        
        // If a column is pressed, return the corresponding button
        if (col) {
            return keypad_buttons[row][col-1];
        }
    }
    
    // No key pressed
    return 0;
}

// Get a new key press (detects change from unpressed to pressed)
char keypad_get_new_key(void) {
    static char last_key = 0;
    char current_key = keypad_get_key();
    
    // If holding the same key, return 0
    if (current_key == last_key) {
        return 0;
    }
    
    // Save the current key for next time
    last_key = current_key;
    
    // Return the key (or 0 if no key is pressed)
    return current_key;
}