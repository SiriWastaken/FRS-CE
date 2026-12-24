#ifndef INPUT_H
#define INPUT_H

#include "menu.h"

/* Scans the keypad. Returns one action per physical key press. */
action_t input_poll(void);

/* Swerve command from the keys held at the last input_poll. */
drive_t input_drive(void);

/* Blocks until every key is up, so the OS does not see the key that closed the program. */
void input_wait_release(void);

#endif
