#include <ctype.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <openthread.h>
#include <openthread/ip6.h>
#include <openthread/message.h>
#include <openthread/udp.h>

#include "udp_listener.h"

LOG_MODULE_REGISTER(udp_listener, CONFIG_REED_APP_LOG_LEVEL);

/* Bytes of payload copied out for logging; longer datagrams are logged truncated. */
#define LOG_PAYLOAD_MAX 64

static otUdpSocket udp_socket;
static uint32_t rx_count;

/* Called in OpenThread context with the OpenThread mutex held. */
static void on_udp_receive(void *context, otMessage *message, const otMessageInfo *info)
{
	char peer[OT_IP6_ADDRESS_STRING_SIZE];
	char text[LOG_PAYLOAD_MAX + 1];
	uint16_t len;
	uint16_t copied;

	ARG_UNUSED(context);

	rx_count++;

	if (!IS_ENABLED(CONFIG_LOG)) {
		return;
	}

	len = otMessageGetLength(message) - otMessageGetOffset(message);
	copied = otMessageRead(message, otMessageGetOffset(message), text,
			       MIN(len, LOG_PAYLOAD_MAX));

	/* Make the payload safe to print as text. */
	for (uint16_t i = 0; i < copied; i++) {
		if (!isprint((unsigned char)text[i])) {
			text[i] = '.';
		}
	}
	text[copied] = '\0';

	otIp6AddressToString(&info->mPeerAddr, peer, sizeof(peer));

	LOG_INF("UDP #%u from [%s]:%u, %u bytes, RSSI %d dBm%s", rx_count, peer, info->mPeerPort,
		len, otMessageGetRss(message), (len > copied) ? " (payload truncated)" : "");
	LOG_INF("  \"%s\"", text);
}

int udp_listener_init(void)
{
	otInstance *instance = openthread_get_default_instance();
	otSockAddr sockaddr = {
		.mPort = CONFIG_REED_UDP_PORT,
	};
	otError error;

	if (instance == NULL) {
		LOG_ERR("OpenThread instance not available");
		return -ENODEV;
	}

	openthread_mutex_lock();

	error = otUdpOpen(instance, &udp_socket, on_udp_receive, NULL);
	if (error != OT_ERROR_NONE) {
		openthread_mutex_unlock();
		LOG_ERR("otUdpOpen failed (%d)", error);
		return -EIO;
	}

	error = otUdpBind(instance, &udp_socket, &sockaddr, OT_NETIF_THREAD);
	if (error != OT_ERROR_NONE) {
		(void)otUdpClose(instance, &udp_socket);
		openthread_mutex_unlock();
		LOG_ERR("otUdpBind failed (%d)", error);
		return -EIO;
	}

	openthread_mutex_unlock();

	LOG_INF("Listening for UDP on port %u", CONFIG_REED_UDP_PORT);

	return 0;
}
