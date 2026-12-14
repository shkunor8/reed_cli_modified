#include <zephyr/kernel.h>

#include <dk_buttons_and_leds.h>

#include "indicator.h"

#define INDICATOR_LED DK_LED1 /* DK LED0 */

struct blink_state {
	struct k_work_delayable work;
	uint8_t toggles_left; /* each blink is two toggles: on, then off */
	bool led_on;
	uint16_t on_ms;
	uint16_t off_ms;
};

static struct blink_state blink;
static bool initialized;
static K_MUTEX_DEFINE(blink_lock);

/* Runs in the system workqueue. */
static void blink_step(struct k_work *work)
{
	ARG_UNUSED(work);

	k_mutex_lock(&blink_lock, K_FOREVER);

	if (blink.toggles_left == 0) {
		(void)dk_set_led_off(INDICATOR_LED);
		blink.led_on = false;
		k_mutex_unlock(&blink_lock);
		return;
	}

	blink.led_on = !blink.led_on;
	(void)dk_set_led(INDICATOR_LED, blink.led_on);
	blink.toggles_left--;

	(void)k_work_reschedule(&blink.work, K_MSEC(blink.led_on ? blink.on_ms : blink.off_ms));

	k_mutex_unlock(&blink_lock);
}

void indicator_init(void)
{
	k_work_init_delayable(&blink.work, blink_step);
	(void)dk_set_led_off(INDICATOR_LED);
	initialized = true;
}

void indicator_blink(uint8_t count, uint16_t on_ms, uint16_t off_ms)
{
	if (!IS_ENABLED(CONFIG_REED_LED_FEEDBACK) || !initialized || count == 0) {
		return;
	}

	k_mutex_lock(&blink_lock, K_FOREVER);
	(void)dk_set_led_off(INDICATOR_LED);
	blink.led_on = false;
	blink.toggles_left = count * 2;
	blink.on_ms = on_ms;
	blink.off_ms = off_ms;
	(void)k_work_reschedule(&blink.work, K_NO_WAIT);
	k_mutex_unlock(&blink_lock);
}
