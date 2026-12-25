#ifndef ROBOTS_H
#define ROBOTS_H

#include <stdbool.h>
#include <stdint.h>

#include "units.h"

/* The robots the player can choose. No calculator headers. */

typedef struct {
    const char *team;    /* up to 4 letters. Digits are also written on the robot */
    const char *name;
    const char *robot;
    uint8_t speed;       /* tenths of a ft/s */
    uint8_t accel;       /* ft/s2 */
    uint8_t range;       /* ft from the speaker */
    uint8_t ready;       /* tenths of a second from picking up a note to being able to shoot it */
    uint8_t moving_hits; /* percent of shots that go in while driving */
    uint8_t turrets;     /* 0 = the whole robot turns to aim */
    int8_t turret_x;     /* inches ahead of the centre. Drawing only */
    int8_t turret_y;     /* inches left of the centre */
    uint8_t length;      /* inches with bumpers, front to back */
    uint8_t width;       /* inches with bumpers */
    uint8_t shape;       /* robot_shape_t */
} robot_spec_t;

#define ROBOT_COUNT 4

extern const robot_spec_t robots[ROBOT_COUNT];

#endif
