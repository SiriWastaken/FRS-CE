#include "render_parts.h"

#include "draw.h"

uint8_t field_lights(const sim_t *sim)
{
    return sim->match.amplified ? 1 + sim->robot.alliance : 0;
}

/* The same rectangle for one alliance. */
static field_rect_t side(alliance_t alliance, int x0, int y0, int x1, int y1)
{
    if (alliance == ALLIANCE_RED)
        return (field_rect_t){ FIELD_LENGTH - x1, y0, FIELD_LENGTH - x0, y1 };
    return (field_rect_t){ x0, y0, x1, y1 };
}

static void triangle(const view_t *view, uint8_t color, alliance_t a, int x0, int y0, int x1, int y1, int x2, int y2)
{
    background_add_triangle(view, color, (int[3][2]){ { field_x(x0, a), y0 }, { field_x(x1, a), y1 }, { field_x(x2, a), y2 } });
}

/* A band between two points, as two triangles. (wx, wy) is its width. */
static void band(const view_t *view, uint8_t color, alliance_t a, int x0, int y0, int x1, int y1, int wx, int wy)
{
    triangle(view, color, a, x0, y0, x1, y1, x1 + wx, y1 + wy);
    triangle(view, color, a, x0, y0, x0 + wx, y0 + wy, x1 + wx, y1 + wy);
}

static void draw_side(const view_t *view, alliance_t a, bool amplified)
{
    const uint8_t color = a == ALLIANCE_RED ? C_RED : C_BLUE, zone = a == ALLIANCE_RED ? C_ZONE_RED : C_ZONE_BLUE;
    const int tape = FIELD_UNITS(2), wall = FIELD_UNITS(6), rail = FIELD_UNITS(3);
    const int front = STAGE_LEG_X, low = STAGE_Y - STAGE_LEG_Y, high = STAGE_Y + STAGE_LEG_Y;

    background_add(view, zone, side(a, 0, 0, WING_X, FIELD_WIDTH));
    background_add(view, color, side(a, WING_X - tape, 0, WING_X, FIELD_WIDTH));
    background_add(view, C_BG, side(a, START_X - tape, AMP_ZONE_Y - FIELD_UNITS(284.1), START_X, AMP_ZONE_Y));
    background_add(view, color, side(a, 0, AMP_ZONE_Y, AMP_ZONE_X, AMP_ZONE_Y + tape));
    background_add(view, color, side(a, AMP_ZONE_X - tape, AMP_ZONE_Y, AMP_ZONE_X, FIELD_WIDTH));
    background_add(view, C_GOLD, side(a, AMP_X - AMP_HALF, FIELD_WIDTH, AMP_X + AMP_HALF, FIELD_WIDTH + rail));
    background_add(view, color, side(a, -wall, 0, 0, FIELD_WIDTH));
    background_add(view, C_GOLD, side(a, -wall, SPEAKER_Y - SPEAKER_HALF, 0, SPEAKER_Y + SPEAKER_HALF));

    /* Subwoofer: gold while amplified. */
    const uint8_t face = amplified ? C_GOLD : color;
    background_add(view, face, side(a, 0, SPEAKER_Y - SUBWOOFER_HALF, SUBWOOFER_X, SPEAKER_Y + SUBWOOFER_HALF));
    triangle(view, face, a, 0, SPEAKER_Y + SUBWOOFER_HALF, SUBWOOFER_X, SPEAKER_Y + SUBWOOFER_HALF, 0, SPEAKER_Y + SUBWOOFER_WALL);
    triangle(view, face, a, 0, SPEAKER_Y - SUBWOOFER_HALF, SUBWOOFER_X, SPEAKER_Y - SUBWOOFER_HALF, 0, SPEAKER_Y - SUBWOOFER_WALL);

    /* The stage's edges and legs. Robots drive under it, and are drawn on top so that they can be seen. */
    band(view, color, a, PODIUM_X, STAGE_Y, front, high, 0, -FIELD_UNITS(3));
    band(view, color, a, PODIUM_X, STAGE_Y, front, low, 0, FIELD_UNITS(3));
    background_add(view, color, side(a, front - FIELD_UNITS(3), low, front, high));
    box_t solids[FIELD_SOLIDS];
    field_solids(solids);
    for (const box_t *leg = solids + FIELD_SOLID_LEGS; leg < solids + FIELD_SOLID_SOURCE; leg += 2) {
        const int ux = (leg->hx * leg->c) >> 8, uy = (leg->hx * leg->s) >> 8;
        const int x0 = leg->x - ux + uy, y0 = leg->y - uy - ux, x1 = leg->x + ux + uy, y1 = leg->y + uy - ux;
        band(view, C_METAL, a, x0, y0, x1, y1, -2 * uy, 2 * ux);
    }

    /* The other alliance's source. */
    triangle(view, a == ALLIANCE_RED ? C_BLUE : C_RED, a, 0, 0, SOURCE_X, 0, 0, SOURCE_Y);
}

void field_draw(const view_t *view, uint8_t lights)
{
    const int mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1);

    background_add(view, C_CARPET, (field_rect_t){ WING_X, 0, FIELD_LENGTH - WING_X, FIELD_WIDTH });
    background_add(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    draw_side(view, ALLIANCE_BLUE, lights == 1);
    draw_side(view, ALLIANCE_RED, lights == 2);
}
