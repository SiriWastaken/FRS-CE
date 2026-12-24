#ifndef RENDER_PARTS_H
#define RENDER_PARTS_H

#include "sim.h"
#include "view.h"

/* The parts of the field screen, shared only between the render_ files.

   Two frame buffers are shown in turn. While the camera stands still, a new frame repaints only what differs from
   what its buffer already holds. render_field.c decides what that is; these draw it. */

typedef struct { int16_t x0, y0, x1, y1; } area_t; /* pixels: x0 <= x < x1 */

/* --- render_background.c: the field without anything that moves --- */

/* Bit per alliance whose hub is lit. */
uint8_t hub_lights(const match_t *match);

/* Paints the whole background and remembers it for background_restore. */
void background_draw(const view_t *view, uint8_t lights);

/* True if what is remembered is the background for this view and these lights. */
bool background_is(const view_t *view, uint8_t lights);

/* Paints one area of the remembered background. The clip region must be set to it. */
void background_restore(const area_t *area);

/* The parts that robots drive under. */
void background_draw_overhead(void);

/* --- render_fuel.c --- */

void fuel_begin(void);

/* Resting fuel in one area. The clip region must be set to it. */
void fuel_draw_resting(const view_t *view, const fuel_t *fuel, const area_t *area);

/* The pixels of `count` tiles in a row. */
area_t fuel_tiles_area(const view_t *view, uint8_t row, uint8_t column, uint8_t count);

/* Draws the fuel that is rolling, or that is in the air, and adds where it was drawn to `spots`. Returns their number. */
uint8_t fuel_draw_moving(const view_t *view, const fuel_t *fuel, bool flying, int16_t (*spots)[2]);

/* Width and height of one fuel. */
uint8_t fuel_pixels(uint8_t zoom);

/* --- render_robot.c --- */

/* Everything the robot covers. */
area_t robot_area(const view_t *view, const robot_t *robot);

/* A picture of the robot is saved while it is not turning, because drawing it from scratch is slow. Call this before
   anything is drawn. Returns true if it used `area` of the screen to make one. */
bool robot_prepare(const view_t *view, const robot_t *robot, area_t *area);

void robot_draw(const view_t *view, const robot_t *robot);

/* --- render_bars.c: scores, clock and status. Text is slow, so each figure is only redrawn when it changes --- */

typedef struct {
    bool drawn; /* false = the bars are not in this buffer */
    uint16_t score[2]; /* with the hub light in the top bit */
    uint8_t alliance, seconds, phase, fps, zoom, fuel, capacity;
} bars_t;

void bars_draw(bars_t *shown, const view_t *view, const sim_t *sim, uint8_t fps);

/* Hopper state in the bottom left of the field. It fits in HOPPER_AREA. */
#define HOPPER_AREA { 0, VIEW_BOTTOM - 13, VIEW_WIDTH, VIEW_BOTTOM }
void hopper_draw(const sim_t *sim, hopper_t state);

void panel_draw_start(const robot_spec_t *spec);
void panel_draw_result(const sim_t *sim);

#endif
