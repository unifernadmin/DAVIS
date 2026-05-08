#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdint.h>
#include "gpio_driver.h"

/* -------- USER CONFIGURATION -------- */

// Port
#define KEYPAD_PORT GPIOE

// Rows
#define KEYPAD_R1 8
#define KEYPAD_R2 10
#define KEYPAD_R3 12
#define KEYPAD_R4 14

// Columns
#define KEYPAD_C1 9
#define KEYPAD_C2 11
#define KEYPAD_C3 13
#define KEYPAD_C4 15

/* -------- API -------- */

void Keypad_Init(void);
char Keypad_GetKey(void);

#endif
