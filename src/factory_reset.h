#ifndef REED_FACTORY_RESET_H_
#define REED_FACTORY_RESET_H_

/**
 * @brief Wipe the stored Thread settings when DK Button 1 is held.
 *
 * Holding Button 1 for CONFIG_REED_FACTORY_RESET_HOLD_MS erases the
 * OpenThread settings (network dataset, role and addresses) and reboots. The
 * device then starts with the dataset from prj.conf, as on first boot.
 *
 * Requires dk_buttons_init() to have been called.
 *
 * @retval 0 on success, negative errno otherwise.
 */
int factory_reset_init(void);

#endif /* REED_FACTORY_RESET_H_ */
