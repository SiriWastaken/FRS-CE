#ifndef ROBOTS_H
#define ROBOTS_H

#include <stdint.h>

#include "units.h"

/* The robots the player can choose. No calculator headers. */

typedef struct {
    /* The shared code uses all of these. */
    const char *team;  /* up to 7 letters. Digits are also written on the robot */
    const char *name;
    const char *robot;
    uint8_t turrets;   /* 0 = a fixed shooter at the rear. Drawing only */
    int8_t turret_x;   /* inches ahead of the centre */
    int8_t turret_y;   /* inches left of the centre */
    uint8_t length;    /* inches with bumpers, front to back, at most 40 */
    uint8_t width;     /* inches with bumpers, at most 40 */
    uint8_t shape;     /* robot_shape_t */
    /* Your own from here on. */
    uint8_t speed;     /* tenths of a ft/s */
    uint8_t accel;     /* ft/s2 */
    uint8_t drivetrain; /* drivetrain_t, in src/engine/drive.h */
} robot_spec_t;

#define ROBOT_COUNT 2

extern const robot_spec_t robots[ROBOT_COUNT];

#endif
