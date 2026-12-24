#include "view.h"

#include "field.h"

#define SCALE_SHIFT 12
#define MARGIN FIELD_UNITS(8)     /* space shown past the walls, so they stay visible */

static int to_units(const view_t *view, int pixels)
{
    return (pixels << SCALE_SHIFT) / (VIEW_SCALE << view->zoom);
}

/* Keeps the viewport over the field. An axis that fits completely is centred. */
static int clamp_axis(int center, int half_view, int size)
{
    int low = half_view - MARGIN;
    int high = size - low;
    if (low >= high)
        return size / 2;
    if (center < low)
        return low;
    return center > high ? high : center;
}

static void clamp(view_t *view)
{
    view->x = clamp_axis(view->x, to_units(view, VIEW_WIDTH / 2), FIELD_LENGTH);
    view->y = clamp_axis(view->y, to_units(view, VIEW_HEIGHT / 2), FIELD_WIDTH);
}

void view_reset(view_t *view)
{
    *view = (view_t){ FIELD_LENGTH / 2, FIELD_WIDTH / 2, 0 };
}

void view_zoom(view_t *view)
{
    view->zoom = view->zoom == VIEW_ZOOM_MAX ? 0 : view->zoom + 1;
    clamp(view);
}

void view_follow(view_t *view, int x, int y)
{
    view->x = x;
    view->y = y;
    clamp(view);
}

int view_pixels(const view_t *view, int units)
{
    return (units * (VIEW_SCALE << view->zoom)) >> SCALE_SHIFT;
}

int view_screen_x(const view_t *view, int x)
{
    return VIEW_WIDTH / 2 + view_pixels(view, x) - view_pixels(view, view->x);
}

int view_screen_y(const view_t *view, int y)
{
    return VIEW_TOP + VIEW_HEIGHT / 2 + view_pixels(view, view->y) - view_pixels(view, y);
}
