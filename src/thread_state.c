#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <openthread.h>
#include <openthread/ip6.h>
#include <openthread/link.h>
#include <openthread/thread.h>
#include <openthread/thread_ftd.h>

#include "thread_state.h"

LOG_MODULE_REGISTER(thread_state, CONFIG_REED_APP_LOG_LEVEL);

#define STATE_FLAGS (OT_CHANGED_THREAD_ROLE | OT_CHANGED_THREAD_PARTITION_ID | \
		     OT_CHANGED_THREAD_RLOC_ADDED | OT_CHANGED_THREAD_ML_ADDR)

/* RLOC16 OpenThread reports when the device has no address (detached/disabled). */
#define RLOC16_INVALID 0xfffe

/* RLOC16 bits 15..10 carry the router ID. */
#define RLOC16_ROUTER_ID(rloc16) ((uint8_t)((rloc16) >> 10))

/* Called with the OpenThread mutex held (OpenThread context). */
static void log_state(otInstance *instance, const char *reason)
{
	char ml_eid[OT_IP6_ADDRESS_STRING_SIZE];
	otDeviceRole role = otThreadGetDeviceRole(instance);
	uint16_t rloc16 = otThreadGetRloc16(instance);

	if (!IS_ENABLED(CONFIG_LOG)) {
		return;
	}

	otIp6AddressToString(otThreadGetMeshLocalEid(instance), ml_eid, sizeof(ml_eid));

	if (rloc16 == RLOC16_INVALID) {
		LOG_INF("%s: role %s, no RLOC16", reason, otThreadDeviceRoleToString(role));
	} else {
		LOG_INF("%s: role %s, RLOC16 0x%04x (router id %u)", reason,
			otThreadDeviceRoleToString(role), rloc16, RLOC16_ROUTER_ID(rloc16));
	}

	if (role == OT_DEVICE_ROLE_DISABLED || role == OT_DEVICE_ROLE_DETACHED) {
		LOG_INF("  ML-EID %s", ml_eid);
		return;
	}

	LOG_INF("  partition 0x%08x, leader router id %u", otThreadGetPartitionId(instance),
		otThreadGetLeaderRouterId(instance));
	LOG_INF("  ML-EID %s", ml_eid);
}

static void on_state_changed(otChangedFlags flags, void *user_data)
{
	ARG_UNUSED(user_data);

	if ((flags & STATE_FLAGS) == 0) {
		return;
	}

	log_state(openthread_get_default_instance(),
		  (flags & OT_CHANGED_THREAD_ROLE) ? "Role changed" : "Address/partition changed");
}

static struct openthread_state_changed_callback state_cb = {
	.otCallback = on_state_changed,
};

int thread_state_init(void)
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
	LOG_INF("Channel %u, PAN ID 0x%04x, router eligible %s, upgrade threshold %u, "
		"selection jitter %u s",
		otLinkGetChannel(instance), otLinkGetPanId(instance),
		otThreadIsRouterEligible(instance) ? "yes" : "no",
		otThreadGetRouterUpgradeThreshold(instance),
		otThreadGetRouterSelectionJitter(instance));
	log_state(instance, "Initial state");
	openthread_mutex_unlock();

	return 0;
}
