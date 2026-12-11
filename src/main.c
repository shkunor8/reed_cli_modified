#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <openthread.h>

#include "role_control.h"
#include "thread_state.h"
#include "udp_listener.h"

LOG_MODULE_REGISTER(reed_app, CONFIG_REED_APP_LOG_LEVEL);

int main(void)
{
	int err;

	/* OpenThread is initialized by its SYS_INIT hook but not started
	 * (CONFIG_OPENTHREAD_MANUAL_START=y), so role control can apply
	 * REED-hold mode before the first attach.
	 */
	LOG_INF("REED power test application started");

	err = thread_state_init();
	if (err) {
		LOG_ERR("Thread state logging unavailable (%d)", err);
	}

	err = role_control_init();
	if (err) {
		LOG_ERR("Role control unavailable (%d)", err);
	}

	/* Start Thread with the stored dataset, or the prj.conf dataset on first boot. */
	err = openthread_run();
	if (err) {
		LOG_ERR("Failed to start OpenThread (%d)", err);
		return 0;
	}

	err = udp_listener_init();
	if (err) {
		LOG_ERR("UDP listener unavailable (%d)", err);
	}

	return 0;
}
