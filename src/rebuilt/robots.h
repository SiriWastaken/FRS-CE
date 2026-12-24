#ifndef ROBOTS_H
#define ROBOTS_H

#include <stdbool.h>
#include <stdint.h>

/* The robots the player can choose. No calculator headers. */

typedef enum { SHAPE_RECTANGLE, SHAPE_CHAMFERED, SHAPE_ROUND, SHAPE_TRAPEZOID } robot_shape_t; /* narrower at the rear only */

typedef struct {
    const char *team;
    const char *name;
    const char *robot;
    uint8_t speed;       /* tenths of a ft/s */
    uint8_t accel;       /* ft/s2 */
    uint8_t push;        /* lb. Shown only: there is nothing to push yet */
    uint8_t fire_rate;   /* fuel per second, at most 32 */
    uint8_t intake_rate; /* fuel per second */
    uint8_t capacity;    /* fuel */
    uint8_t hopper;      /* part of capacity that needs the hopper raised; 0 = no moving hopper */
    uint8_t moving_hits; /* percent of shots that go in while driving */
    uint8_t pass_range;  /* ft */
    uint8_t turrets;     /* 0 = the whole robot turns to aim */
    int8_t turret_x;     /* inches ahead of the centre. Drawing only */
    int8_t turret_y;     /* inches left of the centre. A second turret mirrors it */
    uint8_t length;      /* inches with bumpers, front to back */
    uint8_t width;       /* inches with bumpers */
    uint8_t shape;       /* robot_shape_t, seen from above */
    bool tall;           /* too tall for the trench, which is 22.25 in high */
    uint8_t guesses;     /* GUESS_ flags: which of the above are not from FRS. see README.md for the sources */
} robot_spec_t;

#define GUESS_AIM  1
#define GUESS_PASS 2
#define GUESS_SIZE 4
#define GUESS_TRENCH 8

#define ROBOT_COUNT 23

extern const robot_spec_t robots[ROBOT_COUNT];

#endif
