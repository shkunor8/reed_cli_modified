#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <dk_buttons_and_leds.h>
#include <openthread.h>
#include <openthread/thread.h>
#include <openthread/thread_ftd.h>

#include "indicator.h"
#include "role_control.h"

LOG_MODULE_REGISTER(role_control, CONFIG_REED_APP_LOG_LEVEL);

/* With the leader already a router, a threshold of 1 keeps a REED from upgrading. */
#define REED_HOLD_UPGRADE_THRESHOLD 1

#define ROLE_TOGGLE_BUTTON_MSK DK_BTN1_MSK /* DK Button 0 */

/* LED0 on/off time for the mode feedback blinks. */
#define MODE_BLINK_MS 150

static bool router_mode;
static uint8_t default_upgrade_threshold;

/*
 * In REED-hold mode the device is made router-ineligible whenever it must not
 * be (or become) a router: at stack start, so a router role saved before a
 * reset is not restored (MLE then attaches as a child), and when leaving the
 * router role (MLE then detaches and reattaches as a child). Eligibility is
 * restored as soon as the device is a child, where the threshold of 1 keeps it
 * a REED.
 *
 * Caller must hold the OpenThread mutex.
 */
static void apply_mode(otInstance *instance)
{
	otDeviceRole role = otThreadGetDeviceRole(instance);
	otError error;

	if (router_mode) {
		otThreadSetRouterUpgradeThreshold(instance, default_upgrade_threshold);
		(void)otThreadSetRouterEligible(instance, true);
		LOG_INF("Mode: router allowed (upgrade threshold %u)", default_upgrade_threshold);

		if (role == OT_DEVICE_ROLE_CHILD) {
			error = otThreadBecomeRouter(instance);
			LOG_INF("Requesting router role now (%d)", error);
		}
		return;
	}

	otThreadSetRouterUpgradeThreshold(instance, REED_HOLD_UPGRADE_THRESHOLD);
	LOG_INF("Mode: REED hold (upgrade threshold %u)", REED_HOLD_UPGRADE_THRESHOLD);

	switch (role) {
	case OT_DEVICE_ROLE_CHILD:
		(void)otThreadSetRouterEligible(instance, true);
		break;
	case OT_DEVICE_ROLE_LEADER:
		LOG_WRN("Device is leader; it cannot step down to REED without another router");
		break;
	default:
		/* Disabled, detached or router: become a child first. */
		error = otThreadSetRouterEligible(instance, false);
		if (role == OT_DEVICE_ROLE_ROUTER) {
			LOG_INF("Leaving router role, reattaching as child (%d)", error);
		}
		break;
	}
}

/* Runs in OpenThread context with the OpenThread mutex held. */
static void on_state_changed(otChangedFlags flags, void *user_data)
{
	otInstance *instance = openthread_get_default_instance();
	otDeviceRole role;

	ARG_UNUSED(user_data);

	if (router_mode || (flags & OT_CHANGED_THREAD_ROLE) == 0) {
		return;
	}

	role = otThreadGetDeviceRole(instance);

	if (role == OT_DEVICE_ROLE_CHILD && !otThreadIsRouterEligible(instance)) {
		(void)otThreadSetRouterEligible(instance, true);
		LOG_INF("REED hold: attached as child, router eligibility restored");
	} else if (role == OT_DEVICE_ROLE_ROUTER) {
		(void)otThreadSetRouterEligible(instance, false);
		LOG_INF("REED hold: unexpected router role, reattaching as child");
	}
}

static struct openthread_state_changed_callback state_cb = {
	.otCallback = on_state_changed,
};

/* Runs in the system workqueue. */
static void on_button(uint32_t button_state, uint32_t has_changed)
{
	otInstance *instance = openthread_get_default_instance();

	if ((has_changed & button_state & ROLE_TOGGLE_BUTTON_MSK) == 0) {
		return; /* only act on press, not release */
	}

	openthread_mutex_lock();
	router_mode = !router_mode;
	apply_mode(instance);
	openthread_mutex_unlock();

	/* 1 blink: REED hold, 2 blinks: router mode. */
	indicator_blink(router_mode ? 2 : 1, MODE_BLINK_MS, MODE_BLINK_MS);
}

static struct button_handler button_cb = {
	.cb = on_button,
};

int role_control_init(void)
{
	otInstance *instance = openthread_get_default_instance();
	int err;

	if (instance == NULL) {
		LOG_ERR("OpenThread instance not available");
		return -ENODEV;
	}

	err = openthread_state_changed_callback_register(&state_cb);
	if (err) {
		LOG_ERR("Failed to register state callback (%d)", err);
		return err;
	}

	openthread_mutex_lock();
	default_upgrade_threshold = otThreadGetRouterUpgradeThreshold(instance);
	router_mode = false;
	apply_mode(instance);
	openthread_mutex_unlock();

	dk_button_handler_add(&button_cb);

	LOG_INF("Press Button 0 to toggle REED hold / router mode");

	return 0;
}
