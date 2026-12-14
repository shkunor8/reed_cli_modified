#ifndef REED_INDICATOR_H_
#define REED_INDICATOR_H_

#include <stdint.h>

/**
 * @brief Prepare LED0 for short feedback blinks; it stays off otherwise.
 *
 * Requires dk_leds_init() to have been called.
 */
void indicator_init(void);

/**
 * @brief Blink LED0 a number of times without blocking the caller.
 *
 * A new request replaces one still in progress. Does nothing when
 * CONFIG_REED_LED_FEEDBACK is disabled or indicator_init() has not run.
 *
 * @param count Number of blinks.
 * @param on_ms LED on time per blink, in milliseconds.
 * @param off_ms LED off time between blinks, in milliseconds.
 */
void indicator_blink(uint8_t count, uint16_t on_ms, uint16_t off_ms);

#endif /* REED_INDICATOR_H_ */
