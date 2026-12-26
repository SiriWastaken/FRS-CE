#ifndef ROBOTS_H
#define ROBOTS_H

#include <stdint.h>

#include "units.h"

/* One made-up robot for each drivetrain. No calculator headers. */

typedef struct {
    const char *team;
    const char *name;
    const char *robot;
    uint8_t turrets;
    int8_t turret_x;
    int8_t turret_y;
    uint8_t length;     /* inches */
    uint8_t width;      /* inches */
    uint8_t shape;      /* robot_shape_t */
    uint8_t speed;      /* tenths of a ft/s */
    uint8_t accel;      /* ft/s2 */
    uint8_t drivetrain; /* drivetrain_t */
} robot_spec_t;

#define ROBOT_COUNT 5

extern const robot_spec_t robots[ROBOT_COUNT];

#endif
