#ifndef REED_THREAD_STATE_H_
#define REED_THREAD_STATE_H_

/**
 * @brief Log the current Thread state and every later role or partition change.
 *
 * Must be called after the OpenThread stack is initialized.
 *
 * @retval 0 on success, negative errno otherwise.
 */
int thread_state_init(void);

#endif /* REED_THREAD_STATE_H_ */
