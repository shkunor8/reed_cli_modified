#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>

#include <dk_buttons_and_leds.h>
#include <openthread.h>
#include <openthread/instance.h>

#include "factory_reset.h"
#include "indicator.h"

LOG_MODULE_REGISTER(factory_reset, CONFIG_REED_APP_LOG_LEVEL);

#define FACTORY_RESET_BUTTON_MSK DK_BTN2_MSK /* DK Button 1 */

/* Fast blinks shown before the wipe, then a pause so they (and the log) finish. */
#define WIPE_BLINKS     5
#define WIPE_BLINK_MS   100
#define WIPE_DELAY_MS   (WIPE_BLINKS * 2 * WIPE_BLINK_MS + 200)

static void hold_expired(struct k_work *work);
static void do_wipe(struct k_work *work);

static K_WORK_DELAYABLE_DEFINE(hold_work, hold_expired);
static K_WORK_DELAYABLE_DEFINE(wipe_work, do_wipe);

/* Runs in the system workqueue. */
static void do_wipe(struct k_work *work)
{
	ARG_UNUSED(work);

	/* Deferred logs are otherwise lost in the reboot: flush them now. */
	LOG_PANIC();

	openthread_mutex_lock();
	/* Erases the OpenThread settings and reboots; does not return. */
	otInstanceFactoryReset(openthread_get_default_instance());
	openthread_mutex_unlock();
}

/* Runs in the system workqueue. */
static void hold_expired(struct k_work *work)
{
	ARG_UNUSED(work);

	LOG_WRN("Button 1 held: erasing Thread settings and rebooting");
	indicator_blink(WIPE_BLINKS, WIPE_BLINK_MS, WIPE_BLINK_MS);
	(void)k_work_schedule(&wipe_work, K_MSEC(WIPE_DELAY_MS));
}

/* Runs in the system workqueue. */
static void on_button(uint32_t button_state, uint32_t has_changed)
{
	if ((has_changed & FACTORY_RESET_BUTTON_MSK) == 0) {
		return;
	}

	if (button_state & FACTORY_RESET_BUTTON_MSK) {
		(void)k_work_schedule(&hold_work, K_MSEC(CONFIG_REED_FACTORY_RESET_HOLD_MS));
	} else {
		/* Released before the hold time: no wipe. */
		(void)k_work_cancel_delayable(&hold_work);
	}
}

static struct button_handler button_cb = {
	.cb = on_button,
};

int factory_reset_init(void)
{
	dk_button_handler_add(&button_cb);

	LOG_INF("Hold Button 1 for %u ms to erase Thread settings",
		CONFIG_REED_FACTORY_RESET_HOLD_MS);

	return 0;
}
