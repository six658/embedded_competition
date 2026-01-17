#ifndef MY_BUTTON_H
#define MY_BUTTON_H

#include "main.h"
#include "log.h"
#include "recorder_state.h"

// Button debounce delay
#define DEBOUNCE_DELAY_MS 50 // Button debounce delay in milliseconds

// Button pin definitions
#define RECORD_BUTTON_PIN 24 // Record button GPIO pin
#define STOP_BUTTON_PIN 23   // Stop button GPIO pin

// Pin modes
#define BUTTON_PIN_MODE 0 // Button pin mode (GPIO input)

// Button state flags to prevent double triggering
extern volatile bool record_button_pressed;
extern volatile bool stop_button_pressed;
extern volatile uint64_t last_record_press_time;
extern volatile uint64_t last_stop_press_time;

// Function declarations
/**
 * @brief Initialize buttons and register interrupts
 * @return errcode_t ERRCODE_SUCC on success, otherwise ERRCODE_FAIL
 */
errcode_t button_init(void);

// Button callback declarations
/**
 * @brief Record button handler - starts recording when pressed
 * @param pin GPIO pin that triggered the interrupt
 * @param param Optional callback parameter (unused)
 */
void record_button_callback(pin_t pin, uintptr_t param);

/**
 * @brief Stop button handler - stops current action (recording or playback)
 * @param pin GPIO pin that triggered the interrupt
 * @param param Optional callback parameter (unused)
 */
void stop_button_callback(pin_t pin, uintptr_t param);

#endif /* MY_BUTTON_H */