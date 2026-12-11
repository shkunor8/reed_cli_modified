#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(reed_app, CONFIG_REED_APP_LOG_LEVEL);

int main(void)
{
	/* OpenThread is initialized and started by its SYS_INIT hook
	 * (CONFIG_OPENTHREAD_MANUAL_START=n), using the dataset from prj.conf.
	 */
	LOG_INF("REED power test application started");

	return 0;
}
