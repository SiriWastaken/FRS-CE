#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "field.h"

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

int main(void)
{
    test_geometry();
    puts("field tests passed");
    return 0;
}
