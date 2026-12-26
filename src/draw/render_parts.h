#ifndef RENDER_PARTS_H
#define RENDER_PARTS_H

#include "pieces.h"
#include "sim.h"
#include "view.h"

/* The parts of the field screen, shared only between the render_ files.

   Two frame buffers are shown in turn. While the camera stands still, a new frame repaints only what differs from
   what its buffer already holds. render_field.c decides what that is; these draw it. */

typedef struct { int16_t x0, y0, x1, y1; } area_t; /* pixels: x0 <= x < x1 */

/* --- render_background.c: the field without anything that moves --- */

/* The game's background in its draw_field.c: calls background_add for every part, back to front. It must cover the
   whole carpet. `lights` is what field_lights returned: any number that changes when the background does. */
uint8_t field_lights(const sim_t *sim);
void field_draw(const view_t *view, uint8_t lights);

/* Rectangles and triangles in field units, for field_draw. Triangles end up on top of the rectangles. */
void background_add(const view_t *view, uint8_t color, field_rect_t r);
void background_add_triangle(const view_t *view, uint8_t color, int points[3][2]);
void background_add_overhead(const view_t *view, uint8_t color, field_rect_t r); /* robots drive under it */

/* Paints the whole background and remembers it for background_restore. */
void background_draw(const view_t *view, uint8_t lights);

/* True if what is remembered is the background for this view and these lights. */
bool background_is(const view_t *view, uint8_t lights);

/* Paints one area of the remembered background. The clip region must be set to it. */
void background_restore(const area_t *area);

/* The parts that robots drive under. */
void background_draw_overhead(void);

/* --- draw_pieces.c of each game. If its pieces are in a loose_t, render_loose.h does the work.
       Its pieces.h defines pieces_shown_t and PIECES_MAX_MOVING --- */

void pieces_begin(void);

/* Pieces at rest in one area. The clip region must be set to it. */
void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area);

/* Draws the pieces that are rolling, or that are in the air, and adds where they were drawn to `spots`. Returns their number. */
uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, area_t *spots);

/* Remembers which pieces are at rest in a buffer. */
void pieces_remember(pieces_shown_t *shown, const sim_t *sim);

/* Calls `changed` for every area where the pieces at rest differ from what was remembered. */
void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area));

/* Width and height of the largest piece. */
uint8_t pieces_pixels(uint8_t zoom);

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
    uint16_t score[2]; /* with the gold bar in the top bit */
    uint16_t held;
    uint8_t alliance, seconds, phase, fps, zoom;
} bars_t;

void bars_draw(bars_t *shown, const view_t *view, const sim_t *sim, uint8_t fps);

/* The game's note in the bottom left of the field. It fits in NOTE_AREA. */
#define NOTE_AREA { 0, VIEW_BOTTOM - 13, VIEW_WIDTH, VIEW_BOTTOM }
void note_draw(const char *note, bool gold);

void panel_draw_start(const robot_spec_t *spec);
void panel_draw_result(const sim_t *sim);

#endif
