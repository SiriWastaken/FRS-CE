#include "view.h"

#define SCALE_SHIFT 12
/* The same number of pixels on every field: 8 and 30 in on an FRC field. */
#define MARGIN (int)(FIELD_UNITS(8) * 245L / VIEW_SCALE)  /* space shown past the walls, so they stay visible */
#define CLEAR  (int)(FIELD_UNITS(30) * 245L / VIEW_SCALE) /* kept between the point followed and the edge of the view */

/* Half the viewport in field units at 1x. */
#define HALF_WIDTH  (int)(VIEW_WIDTH / 2 * 4096L / VIEW_SCALE)
#define HALF_HEIGHT (int)(VIEW_HEIGHT / 2 * 4096L / VIEW_SCALE)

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

static int follow_axis(int center, int point, int half_view)
{
    const int limit = half_view - CLEAR;
    if (point > center + limit)
        return point + limit / 2;
    if (point < center - limit)
        return point - limit / 2;
    return center;
}

static void look_at(view_t *view, int x, int y)
{
    view->x = clamp_axis(x, HALF_WIDTH >> view->zoom, FIELD_LENGTH);
    view->y = clamp_axis(y, HALF_HEIGHT >> view->zoom, FIELD_WIDTH);
    view->left = view_pixels(view, view->x) - VIEW_WIDTH / 2;
    view->top = view_pixels(view, view->y) + VIEW_TOP + VIEW_HEIGHT / 2;
}

void view_reset(view_t *view)
{
    view->zoom = 0;
    look_at(view, FIELD_LENGTH / 2, FIELD_WIDTH / 2);
}

void view_zoom(view_t *view)
{
    view->zoom = view->zoom == VIEW_ZOOM_MAX ? 0 : view->zoom + 1;
    look_at(view, view->x, view->y);
}

void view_follow(view_t *view, int x, int y)
{
    const int to_x = follow_axis(view->x, x, HALF_WIDTH >> view->zoom);
    const int to_y = follow_axis(view->y, y, HALF_HEIGHT >> view->zoom);
    if (to_x != view->x || to_y != view->y)
        look_at(view, to_x, to_y);
}

int view_pixels(const view_t *view, int units)
{
    return (units * (VIEW_SCALE << view->zoom)) >> SCALE_SHIFT;
}

int view_length(const view_t *view, int units)
{
    return (units * (VIEW_SCALE << view->zoom) + (1 << (SCALE_SHIFT - 1))) >> SCALE_SHIFT;
}

int view_screen_x(const view_t *view, int x)
{
    return view_pixels(view, x) - view->left;
}

int view_screen_y(const view_t *view, int y)
{
    return view->top - view_pixels(view, y);
}
