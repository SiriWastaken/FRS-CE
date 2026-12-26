#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

#include "field.h"

/* Camera over the field. Converts field units to screen pixels. No calculator headers. */

#define VIEW_TOP    22
#define VIEW_BOTTOM 222
#define VIEW_WIDTH  320
#define VIEW_HEIGHT (VIEW_BOTTOM - VIEW_TOP)
/* Pixels per field unit at 1x, times 4096: the largest that shows the whole field with its rails.
   Largest product: a field's length at the largest zoom, about 5.1 million for any field. Inside a signed 24-bit int. */
#define VIEW_FIT_X ((VIEW_WIDTH - 8) * 4096L / FIELD_LENGTH)
#define VIEW_FIT_Y ((VIEW_HEIGHT - 12) * 4096L / FIELD_WIDTH)
#define VIEW_SCALE ((int)(VIEW_FIT_X < VIEW_FIT_Y ? VIEW_FIT_X : VIEW_FIT_Y))

/* FTC and VEX fields are 12 ft, FRC fields 54. Their robots are larger on the screen, so they need less zoom. */
#define FIELD_IS_SMALL (FIELD_LENGTH < FIELD_UNITS(300))
#define VIEW_ZOOM_MAX (FIELD_IS_SMALL ? 1 : 2) /* zoom 0, 1, 2 = 1x, 2x, 4x */

typedef struct {
    int x, y; /* field point at the middle of the viewport */
    uint8_t zoom;
    int left, top; /* pixels from the field origin to the left of the screen, and up to the top of it */
} view_t;

/* Whole field visible. */
void view_reset(view_t *view);

/* Next zoom level: 1x, 2x, 4x, then 1x again. */
void view_zoom(view_t *view);

/* Keeps a field point in view. The camera stands still until the point nears an edge, then jumps ahead of it:
   while it stands still only what changed has to be drawn. */
void view_follow(view_t *view, int x, int y);

/* Pixels from the field origin at this zoom. Rounded before the camera is subtracted, so nothing shifts by
   a pixel against anything else when the camera moves. */
int view_pixels(const view_t *view, int units);

/* Length in pixels, rounded to the nearest. */
int view_length(const view_t *view, int units);

int view_screen_x(const view_t *view, int x);
int view_screen_y(const view_t *view, int y);

#endif
