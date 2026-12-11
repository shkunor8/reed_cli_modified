#ifndef REED_UDP_LISTENER_H_
#define REED_UDP_LISTENER_H_

/**
 * @brief Open a UDP socket on CONFIG_REED_UDP_PORT and log every datagram received.
 *
 * Must be called after the OpenThread stack is initialized.
 *
 * @retval 0 on success, negative errno otherwise.
 */
int udp_listener_init(void);

#endif /* REED_UDP_LISTENER_H_ */
