#include "notes.h"

#include <stdlib.h>

#define HIT_SIZE FIELD_UNITS(5) /* half size used against structures */
#define SLOW     64             /* position units per step: slower than this it stops */

void notes_reset(notes_t *notes)
{
    note_t *note = notes->note;
    const uint16_t seed = notes->seed;

    *notes = (notes_t){ .seed = seed * 25173u + 13849u };
    for (uint8_t i = 0; i < 5; i++, note++)
        *note = (note_t){ NOTE_RESTING, .x = FIELD_LENGTH / 2 << 8, .y = (FIELD_UNITS(29.64) + i * FIELD_UNITS(66)) << 8 };
    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++, note++)
            *note = (note_t){ NOTE_RESTING, .x = field_x(FIELD_UNITS(114), a) << 8, .y = (STAGE_Y + i * FIELD_UNITS(57)) << 8 };
}

int notes_random(notes_t *notes, int limit)
{
    notes->seed = notes->seed * 25173u + 13849u;
    return (notes->seed >> 4) % limit;
}

bool notes_launch(notes_t *notes, int x, int y, int dx, int dy, int speed, bool scores)
{
    for (note_t *note = notes->note; note < notes->note + NOTES_MAX; note++) {
        if (note->state != NOTE_NONE)
            continue;
        const int ax = abs(dx), ay = abs(dy);
        const uint8_t flight = (ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8) / speed + 1;
        *note = (note_t){ scores ? NOTE_SCORING : NOTE_FLYING, flight, x, y, (dx << 8) / flight, (dy << 8) / flight };
        return true;
    }
    return false;
}

bool notes_touch(notes_t *notes, const box_t *robot, bool room)
{
    const int reach_x = robot->hx + NOTE_RADIUS, reach_y = robot->hy + NOTE_RADIUS, reach = reach_x + reach_y;
    bool taken = false;

    for (note_t *note = notes->note; note < notes->note + NOTES_MAX; note++) {
        if (note->state != NOTE_RESTING && note->state != NOTE_ROLLING)
            continue;
        const int dx = (note->x >> 8) - robot->x, dy = (note->y >> 8) - robot->y;
        if (abs(dx) >= reach || abs(dy) >= reach)
            continue;
        /* In the robot's own frame: ahead is towards its front. */
        const int ahead = (dx * robot->c + dy * robot->s) >> 8, aside = (dy * robot->c - dx * robot->s) >> 8;
        const int deep_x = reach_x - abs(ahead), deep_y = reach_y - abs(aside);
        if (deep_x <= 0 || deep_y <= 0)
            continue;
        if (room && !taken && ahead > robot->hx - FIELD_UNITS(4) && abs(aside) < robot->hy - FIELD_UNITS(2)) {
            note->state = NOTE_NONE;
            taken = true;
            continue;
        }
        /* Out by the shortest way, and it keeps going a little. */
        int nx = robot->c, ny = robot->s, deep = deep_x;
        if (deep_y < deep_x)
            nx = -robot->s, ny = robot->c, deep = deep_y;
        if ((deep_y < deep_x ? aside : ahead) < 0)
            nx = -nx, ny = -ny;
        note->x += nx * deep;
        note->y += ny * deep;
        note->vx = nx * (deep / 2);
        note->vy = ny * (deep / 2);
        note->state = NOTE_ROLLING;
    }
    return taken;
}

/* Off the outer walls. Returns true if it touched one. */
static bool bounce(int *position, int *speed, int size)
{
    const int low = NOTE_RADIUS << 8, high = (size - NOTE_RADIUS) << 8;
    if (*position >= low && *position <= high)
        return false;
    *position = *position < low ? low : high;
    *speed = -*speed / 2;
    return true;
}

/* Moves a note out of the structures it touches. Returns true if there were any. */
static bool leave_solids(note_t *note, const box_t *solids)
{
    box_t box = { note->x >> 8, note->y >> 8, HIT_SIZE, HIT_SIZE, 256, 0 };
    contact_t hit;
    bool touched = false;

    for (const box_t *solid = solids; solid < solids + FIELD_SOLIDS; solid++) {
        const int reach = box_reach(solid) + HIT_SIZE * 3 / 2;
        if (abs(box.x - solid->x) >= reach || abs(box.y - solid->y) >= reach || !boxes_collide(&box, solid, &hit))
            continue;
        touched = true;
        note->x += hit.nx * hit.depth;
        note->y += hit.ny * hit.depth;
        box.x = note->x >> 8;
        box.y = note->y >> 8;
    }
    return touched;
}

static void roll(note_t *note, const box_t *solids)
{
    if (leave_solids(note, solids)) {
        note->vx = note->vy = 0;
        if (leave_solids(note, solids)) { /* caught between two: work it out towards the middle of the field */
            note->x += note->x < FIELD_LENGTH / 2 << 8 ? FIELD_UNITS(4) << 8 : -(FIELD_UNITS(4) << 8);
            return;
        }
    }
    bool wall = bounce(&note->x, &note->vx, FIELD_LENGTH);
    wall |= bounce(&note->y, &note->vy, FIELD_WIDTH);
    note->vx -= note->vx / 4;
    note->vy -= note->vy / 4;
    if (!wall && abs(note->vx) < SLOW && abs(note->vy) < SLOW)
        note->state = NOTE_RESTING;
}

uint8_t notes_step(notes_t *notes, const box_t *solids)
{
    uint8_t scored = 0;

    for (note_t *note = notes->note; note < notes->note + NOTES_MAX; note++) {
        if (note->state <= NOTE_RESTING)
            continue;
        note->x += note->vx;
        note->y += note->vy;
        if (note->state == NOTE_ROLLING) {
            roll(note, solids);
        } else if (!--note->flight) {
            if (note->state == NOTE_SCORING) {
                note->state = NOTE_NONE;
                scored++;
            } else {
                note->state = NOTE_ROLLING;
                note->vx /= 4;
                note->vy /= 4;
            }
        }
    }
    return scored;
}

bool notes_moving(const notes_t *notes)
{
    for (uint8_t i = 0; i < NOTES_MAX; i++)
        if (notes->note[i].state > NOTE_RESTING)
            return true;
    return false;
}
