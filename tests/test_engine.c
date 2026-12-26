#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "field.h"
#include "loose.h"
#include "periods.h"
#include "random.h"

#define TURN 65536

static body_t start(int heading)
{
    return (body_t){ .x = FIELD_LENGTH / 2 << 8, .y = FIELD_WIDTH / 2 << 8, .heading = heading };
}

static void drive(body_t *body, drivetrain_t drivetrain, drive_t keys, int steps)
{
    while (steps--)
        drive_robot(body, drivetrain, &keys, drive_speed(50), drive_accel(20), drive_turn(&keys, drivetrain) * DRIVE_MAX_SPIN);
}

/* Speed along an angle from the way the body faces, in position units per step. */
static double speed(const body_t *body, double angle)
{
    const double a = angle + body->heading * 2 * 3.14159265358979 / TURN;
    return body->vx * cos(a) + body->vy * sin(a);
}

static void test_drivetrains(void)
{
    const double full = drive_speed(50), quarter = 3.14159265358979 / 2;
    static const double strafe[] = { [DRIVE_SWERVE] = 1, [DRIVE_MECANUM] = 0.75, [DRIVE_SLIDE] = 0.5 };

    for (int heading = 0; heading < TURN; heading += TURN / 16) {
        /* Holonomic: the arrows are the screen's, and strafing is slower. */
        for (int d = DRIVE_SWERVE; d <= DRIVE_SLIDE; d++) {
            body_t body = start(heading);
            drive(&body, d, (drive_t){ .y = 1 }, 40);
            const double face = heading * 2 * 3.14159265358979 / TURN;
            assert(fabs(speed(&body, 0) - full * sin(face)) < full / 50);
            assert(fabs(speed(&body, quarter) - full * cos(face) * strafe[d]) < full / 50);
        }
        /* Differential: up is ahead whichever way it faces, and it never strafes. */
        for (int d = DRIVE_TANK; d <= DRIVE_OMNI; d++) {
            body_t body = start(heading);
            drive(&body, d, (drive_t){ .y = 1 }, 40);
            assert(fabs(speed(&body, 0) - full) < full / 50 && fabs(speed(&body, quarter)) < full / 50);
            drive(&body, d, (drive_t){ .y = -1 }, 80);
            assert(fabs(speed(&body, 0) + full) < full / 50);
            drive(&body, d, (drive_t){ 0 }, 80); /* and stops completely, or the screen would be drawn for ever */
            assert(!body.vx && !body.vy && !body.spin);
        }
    }

    /* Left and right turn it on the spot. */
    body_t body = start(0);
    drive(&body, DRIVE_TANK, (drive_t){ .x = -1 }, 8);
    assert(body.heading > TURN / 8 && body.heading < TURN / 2 && body.x == start(0).x && body.y == start(0).y);
    /* The turn keys work too, and against the arrows they cancel out. */
    const drive_t both = { .x = -1, .turn = -1 }, one = { .turn = 1 };
    assert(drive_turn(&both, DRIVE_TANK) == 0 && drive_turn(&both, DRIVE_SWERVE) == -1 && drive_turn(&one, DRIVE_OMNI) == 1);

    /* In a turn omni wheels slide outwards, the others do not. */
    double slide[2];
    for (int d = 0; d < 2; d++) {
        body = start(0);
        drive(&body, DRIVE_TANK + d, (drive_t){ .y = 1 }, 20);
        drive(&body, DRIVE_TANK + d, (drive_t){ .x = 1, .y = 1 }, 6);
        slide[d] = speed(&body, quarter);
    }
    assert(fabs(slide[0]) < full / 50 && slide[1] > full / 5);
}

static void test_periods(void)
{
    static const period_t periods[] = { { 0 }, { 2, .enabled = true }, { .seconds = 1 }, { 3, .enabled = true, .runs_on = true }, { 4, .enabled = true }, { 0 } };
    static const int shown[] = { 2, 2, 1, 0, 7, 6, 5, 4, 3, 2, 1 };
    uint8_t phase = 0, second = 0;
    uint16_t left = 0;

    assert(!period_step(periods, &phase, &left) && phase == 0 && period_seconds(periods, 0, 0) == shown[second++]);
    period_enter(periods, 1, &phase, &left);
    for (int step = 0; step < 10 * SIM_STEPS_PER_SECOND; step++) {
        if (step % SIM_STEPS_PER_SECOND == 0)
            assert(period_seconds(periods, phase, left) == shown[second++]);
        period_step(periods, &phase, &left);
    }
    assert(phase == 5 && !period_step(periods, &phase, &left) && phase == 5);
}

static void test_loose(void)
{
    static const piece_kind_t kinds[] = { { .radius = 12, .hit = 8 }, { .radius = 28, .hit = 20 }, { .radius = 40, .hit = 40, .heavy = true } };
    piece_t piece[3] = { 0 };
    const loose_t loose = { piece, 3, kinds };
    const int x = FIELD_LENGTH / 2, y = FIELD_WIDTH / 2;
    const box_t robot = { x, y, 72, 72, 256, 0 };
    const field_rect_t right = { x, 0, FIELD_LENGTH, FIELD_WIDTH };
    uint8_t scored[3] = { 0 };

    /* Takes only the kind it wants. The other is pushed away, and rolls to a stop outside the robot. */
    piece[0] = (piece_t){ PIECE_RESTING, .kind = 1, .x = (x + 80) << 8, .y = y << 8 };
    piece[1] = (piece_t){ PIECE_RESTING, .kind = 0, .x = (x + 80) << 8, .y = y << 8 };
    assert(loose_in_area(&loose, 0, &right) == 1 && loose_in_area(&loose, 1, &right) == 1 && !loose_in_area(&loose, 2, &right));
    assert(loose_touch(&loose, &robot, 1 << 0) == &piece[1] && piece[1].state == PIECE_NONE);
    assert(piece[0].state == PIECE_ROLLING);
    for (int i = 0; i < 100 && loose_moving(&loose); i++)
        loose_step(&loose, NULL, 0, scored);
    assert(piece[0].state == PIECE_RESTING && piece[0].x >> 8 >= x + 72 + 28);

    /* Thrown, it scores where it lands. */
    assert(loose_launch(&loose, 1, x << 8, y << 8, 200, 0, 50, true));
    for (int i = 0; i < 20; i++)
        loose_step(&loose, NULL, 0, scored);
    assert(scored[1] == 1 && !scored[0]);
}

static void test_random(void)
{
    int seen[10] = { 0 };
    uint16_t seed = 0;
    for (int i = 0; i < 10000; i++)
        seen[random_below(&seed, 10)]++;
    for (int i = 0; i < 10; i++)
        assert(seen[i] > 800 && seen[i] < 1200);
}

int main(void)
{
    test_drivetrains();
    test_periods();
    test_loose();
    test_random();
    puts("engine tests passed");
    return 0;
}
