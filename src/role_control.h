#ifndef REED_ROLE_CONTROL_H_
#define REED_ROLE_CONTROL_H_

/**
 * @brief Hold the device as a REED and let DK Button 0 toggle router operation.
 *
 * The device starts in REED-hold mode: router upgrade threshold 1, so it does
 * not upgrade while the leader is a router, and a router role saved before a
 * reset is not restored. Each Button 0 press toggles between:
 * - router mode: the default upgrade threshold is restored and, if the device
 *   is a child, it requests a router ID immediately;
 * - REED-hold mode: the threshold is set to 1 and, if the device is a router,
 *   it gives up the router role and reattaches as a child.
 *
 * After each press LED0 blinks once for REED hold or twice for router mode.
 *
 * Call after the OpenThread stack is initialized and before it is started
 * with openthread_run(), so that REED-hold mode applies from the first attach.
 * Requires dk_buttons_init() and indicator_init() to have been called.
 *
 * @retval 0 on success, negative errno otherwise.
 */
int role_control_init(void);

#endif /* REED_ROLE_CONTROL_H_ */
