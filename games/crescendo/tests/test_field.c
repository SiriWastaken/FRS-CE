#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "field.h"

/* Tags stand a little off the surface they are mounted on: this is how far, in inches, along the tag's direction. */
static double gap(const box_t *box, double x, double y)
{
    const double dx = x * 8 - box->x, dy = y * 8 - box->y, c = box->c / 256.0, s = box->s / 256.0;
    const double ahead = fabs(dx * c + dy * s) - box->hx, aside = fabs(dy * c - dx * s) - box->hy;
    return (ahead > aside ? ahead : aside) / 8;
}

/* Every solid is one box for blue's side and its mirror image for red's. */
static void test_mirror(const box_t *solids)
{
    for (int i = 0; i < FIELD_SOLIDS; i += 2) {
        assert(solids[i].x + solids[i + 1].x == FIELD_LENGTH && solids[i].y == solids[i + 1].y);
        assert(solids[i].hx == solids[i + 1].hx && solids[i].c == solids[i + 1].c && solids[i].s == -solids[i + 1].s);
    }
}

/* Tag positions (inches) from WPILib's 2024-crescendo AprilTag layout. */
static void test_tags(const box_t *solids)
{
    static const double blue_source[2][2] = { { 593.68, 9.68 }, { 637.21, 34.79 } };
    static const double red_source[2][2] = { { 14.02, 34.79 }, { 57.54, 9.68 } };
    for (int i = 0; i < 2; i++) {
        assert(fabs(gap(&solids[FIELD_SOLID_SOURCE + ALLIANCE_BLUE], blue_source[i][0], blue_source[i][1])) < 1);
        assert(fabs(gap(&solids[FIELD_SOLID_SOURCE + ALLIANCE_RED], red_source[i][0], red_source[i][1])) < 1);
    }
    assert(abs(SPEAKER_Y - (int)(218.42 * 8)) <= 4 && abs(AMP_X - (int)(72.5 * 8)) <= 4); /* tags 7, 6 */

    /* The stage tags are on its core, which is centred between the legs. */
    const double x = (182.73 * 2 + 209.48) / 3, y = (146.19 + 177.1 + 161.62) / 3;
    assert(fabs((PODIUM_X + 2 * STAGE_LEG_X) / 24.0 - x) < 4 && fabs(STAGE_Y / 8.0 - y) < 0.5);
}

static void test_stage(void)
{
    static const struct { double x, y; bool in; } points[] = {
        { 170, 161, true }, { 215, 161, true }, { 215, 195, true }, { 215, 128, true },
        { 90, 161, false }, { 250, 161, false }, { 140, 215, false }, { 140, 108, false }, { 325, 161, false },
    };
    for (unsigned i = 0; i < sizeof points / sizeof *points; i++)
        for (int turn = 0; turn < 8; turn++) {
            const double a = turn * 0.785398;
            const box_t box = { points[i].x * 8, points[i].y * 8, 128, 128, lround(cos(a) * 256), lround(sin(a) * 256) };
            box_t red = box;
            red.x = FIELD_LENGTH - box.x;
            assert(field_in_stage(&box, ALLIANCE_BLUE) == points[i].in && field_in_stage(&red, ALLIANCE_RED) == points[i].in);
            assert(!field_in_stage(&red, ALLIANCE_BLUE));
        }
}

int main(void)
{
    box_t solids[FIELD_SOLIDS];
    field_solids(solids);
    test_mirror(solids);
    test_tags(solids);
    test_stage();
    puts("field tests passed");
    return 0;
}
