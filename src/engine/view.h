#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

/* Camera over the field. Converts field units to screen pixels. No calculator headers. */

#define VIEW_TOP    22
#define VIEW_BOTTOM 222
#define VIEW_WIDTH  320
#define VIEW_HEIGHT (VIEW_BOTTOM - VIEW_TOP)
/* Pixels per field unit at 1x, times 4096. The field is 311 px long at 1x.
   Largest product: 5210 * (245 << 2) = 5.1 million, inside a signed 24-bit int. */
#define VIEW_SCALE  245
#define VIEW_ZOOM_MAX 2 /* zoom 0, 1, 2 = 1x, 2x, 4x */

typedef struct {
    int x, y; /* field point at the middle of the viewport */
    uint8_t zoom;
} view_t;

/* Whole field visible. */
void view_reset(view_t *view);

/* Next zoom level: 1x, 2x, 4x, then 1x again. */
void view_zoom(view_t *view);

/* Centres on a field point, as far as the field edges allow. */
void view_follow(view_t *view, int x, int y);

/* Pixels from the field origin at this zoom. Rounded before the camera is subtracted, so everything
   scrolls together and a result can be reused while the zoom stays the same. */
int view_pixels(const view_t *view, int units);

int view_screen_x(const view_t *view, int x);
int view_screen_y(const view_t *view, int y);

#endif
