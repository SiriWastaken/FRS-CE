#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "field.h"
#include "view.h"

static void test_view(void)
{
    view_t view;
    view_reset(&view);

    /* 1x shows the whole field, keeps its proportions and does not pan. */
    int w = view_screen_x(&view, FIELD_LENGTH) - view_screen_x(&view, 0);
    int h = view_screen_y(&view, 0) - view_screen_y(&view, FIELD_WIDTH);
    assert(view_screen_x(&view, 0) >= 0 && view_screen_x(&view, FIELD_LENGTH) <= VIEW_WIDTH);
    assert(view_screen_y(&view, FIELD_WIDTH) >= VIEW_TOP && view_screen_y(&view, 0) <= VIEW_BOTTOM);
    assert(abs(w * FIELD_WIDTH - h * FIELD_LENGTH) <= FIELD_LENGTH + FIELD_WIDTH); /* each side within a pixel */
    view_follow(&view, 0, 0);
    assert(view.x == FIELD_LENGTH / 2 && view.y == FIELD_WIDTH / 2);

    /* Zoomed in, every corner can be brought into view, and a robot stays in it. */
    while (view.zoom < VIEW_ZOOM_MAX) {
        view_zoom(&view);
        for (int corner = 0; corner < 4; corner++) {
            int cx = corner & 1 ? FIELD_LENGTH : 0, cy = corner & 2 ? FIELD_WIDTH : 0;
            view_follow(&view, cx, cy);
            int x = view_screen_x(&view, cx), y = view_screen_y(&view, cy);
            assert(x > 0 && x < VIEW_WIDTH && y > VIEW_TOP && y < VIEW_BOTTOM);
        }
        /* A robot that drives about stays at least 14 pixels, at 1x, inside the view, or as far as the field edge allows,
           and the camera moves only now and then. */
        int x = FIELD_LENGTH / 2, y = FIELD_WIDTH / 2, dx = 0, dy = 0, moves = 0;
        const int margin = (14 << view.zoom) - 1, edge = FIELD_IS_SMALL ? 72 : 136, step = FIELD_IS_SMALL ? 36 : 88;
        view_follow(&view, x, y);
        for (int i = 0; i < 20000; i++) {
            if (rand() % 25 == 0)
                dx = (rand() % 3 - 1) * step, dy = (rand() % 3 - 1) * step; /* 14 ft/s, or 6 */
            if (x + dx > edge && x + dx < FIELD_LENGTH - edge)
                x += dx;
            if (y + dy > edge && y + dy < FIELD_WIDTH - edge)
                y += dy;
            const view_t before = view;
            view_follow(&view, x, y);
            moves += view.x != before.x || view.y != before.y;
            int sx = view_screen_x(&view, x), sy = view_screen_y(&view, y);
            assert(sx >= margin || view_screen_x(&view, 0) >= 0);
            assert(sx <= VIEW_WIDTH - margin || view_screen_x(&view, FIELD_LENGTH) <= VIEW_WIDTH);
            assert(sy >= VIEW_TOP + margin || view_screen_y(&view, FIELD_WIDTH) >= VIEW_TOP);
            assert(sy <= VIEW_BOTTOM - margin || view_screen_y(&view, 0) <= VIEW_BOTTOM);
        }
        printf("  zoom %d: the camera moves on %d%% of steps\n", view.zoom, moves / 200);
        assert(moves < 20000 / 4);
    }
    assert(view.zoom == VIEW_ZOOM_MAX);

    /* Zooming back out recentres the field. */
    view_zoom(&view);
    assert(view.zoom == 0);
    assert(view.x == FIELD_LENGTH / 2 && view.y == FIELD_WIDTH / 2);
}

int main(void)
{
    test_view();
    puts("view tests passed");
    return 0;
}
