#ifndef KEYPAD_H
#define KEYPAD_H

#include <avr/io.h>
#include <stdbool.h>

// Initialize keypad hardware
void keypad_init(void);

// Get the pressed key (returns 0 if no key is pressed)
char keypad_get_key(void);

// Get a new key press (only detects changes from unpressed to pressed)
char keypad_get_new_key(void);

// Keypad dimension defines
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 3

// Define row and column pins
#define ROW1_PIN PORTD2
#define ROW2_PIN PORTD3
#define ROW3_PIN PORTD4
#define ROW4_PIN PORTD5
#define COL1_PIN PORTD6
#define COL2_PIN PORTD7
#define COL3_PIN PORTB0

#endif // KEYPAD_H