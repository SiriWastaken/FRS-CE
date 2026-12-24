#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "field.h"
#include "view.h"

static field_rect_t find(field_kind_t kind, alliance_t alliance)
{
    for (int i = 0; i < FIELD_ELEMENT_COUNT; i++)
        if (field_elements[i].kind == kind)
            return field_rect(&field_elements[i], alliance);
    abort();
}

/* Within half an inch. Tags stand about 0.3 in off the surface they are mounted on. */
static int near(int units, double inches)
{
    return abs(units - (int)(inches * 8)) <= 4;
}

static void test_geometry(void)
{
    /* Checked against tag positions (inches) in WPILib's 2026-rebuilt-welded AprilTag layout. */
    field_rect_t blue = find(FIELD_HUB, ALLIANCE_BLUE), red = find(FIELD_HUB, ALLIANCE_RED);
    assert(near(blue.x0, 158.34) && near(blue.x1, 205.87)); /* tags 26, 20 */
    assert(near(blue.y0, 135.09) && near(blue.y1, 182.60)); /* tags 18, 21 */
    assert(near(red.x0, 445.35) && near(red.x1, 492.88));   /* tags 4, 10 */

    field_rect_t tower = find(FIELD_TOWER_BASE, ALLIANCE_BLUE), red_tower = find(FIELD_TOWER_BASE, ALLIANCE_RED);
    assert(near((tower.y0 + tower.y1) / 2, 147.47));         /* tag 31 */
    assert(near((red_tower.y0 + red_tower.y1) / 2, 170.22)); /* tag 15 */

    field_rect_t outpost = find(FIELD_OUTPOST, ALLIANCE_BLUE), red_outpost = find(FIELD_OUTPOST, ALLIANCE_RED);
    assert(near((outpost.y0 + outpost.y1) / 2, 26.22));          /* tag 29 */
    assert(near((red_outpost.y0 + red_outpost.y1) / 2, 291.47)); /* tag 13 */

    /* Trench, bump and hub fill the field width with no gaps. */
    field_rect_t arm = find(FIELD_TRENCH_ARM, ALLIANCE_BLUE), base = find(FIELD_TRENCH_BASE, ALLIANCE_BLUE);
    field_rect_t bump = find(FIELD_BUMP, ALLIANCE_BLUE);
    assert(arm.y0 == 0 && arm.y1 == base.y0 && base.y1 == bump.y0 && bump.y1 == blue.y0);

    for (int i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        field_rect_t r = field_elements[i].rect;
        assert(r.x0 < r.x1 && r.y0 < r.y1 && r.y0 >= 0 && r.y1 <= FIELD_WIDTH);
    }
}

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
        /* A robot that drives about stays at least 30 in inside the view, or as far as the field edge allows,
           and the camera moves only now and then. */
        int x = FIELD_LENGTH / 2, y = FIELD_WIDTH / 2, dx = 0, dy = 0, moves = 0;
        const int margin = view_pixels(&view, FIELD_UNITS(30)) - 1;
        view_follow(&view, x, y);
        for (int i = 0; i < 20000; i++) {
            if (rand() % 25 == 0)
                dx = (rand() % 3 - 1) * 88, dy = (rand() % 3 - 1) * 88; /* 14 ft/s */
            if (x + dx > 136 && x + dx < FIELD_LENGTH - 136)
                x += dx;
            if (y + dy > 136 && y + dy < FIELD_WIDTH - 136)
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
    test_geometry();
    test_view();
    puts("field tests passed");
    return 0;
}
