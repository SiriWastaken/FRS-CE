#ifndef RENDER_FIELD_H
#define RENDER_FIELD_H

#include "sim.h"
#include "view.h"

/* Call once, after gfx_Begin. */
void render_field_begin(void);

/* Call when anything else has been drawn: the next frames are then drawn from scratch. */
void render_field_reset(void);

/* Draws the field, the robot, the fuel and the scoreboard to the back buffer. Swap the buffers after each call. */
void render_field(const view_t *view, const sim_t *sim, uint8_t fps);

#endif
