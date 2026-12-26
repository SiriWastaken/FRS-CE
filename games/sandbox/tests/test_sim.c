#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "sim.h"

static sim_t sim;

static void run(drive_t drive, int steps)
{
    while (steps--)
        sim_step(&sim, &drive);
}

static void clear(void)
{
    for (int i = 0; i < PIECES; i++)
        sim.piece[i].state = PIECE_NONE;
}

static void put(double x, double y, int heading)
{
    sim.robot.body = (body_t){ .x = (int)(x * 8) << 8, .y = (int)(y * 8) << 8, .heading = heading };
}

static void piece(int i, kind_t kind, double x, double y)
{
    sim.piece[i] = (piece_t){ PIECE_RESTING, .kind = kind, .x = (int)(x * 8) << 8, .y = (int)(y * 8) << 8 };
}

static void begin(int robot)
{
    sim_reset(&sim, ALLIANCE_BLUE, &robots[robot]);
    sim_start(&sim);
    clear();
}

static void test_goals(void)
{
    /* Pushed along, then against the wall it stops the robot. */
    begin(0);
    put(80, 100, 0);
    piece(0, KIND_GOAL, 100, 100);
    run((drive_t){ .y = 1 }, 16);
    assert(sim.piece[0].x >> 8 > FIELD_UNITS(101));
    run((drive_t){ .y = 1 }, 80);
    assert(sim.piece[0].x >> 8 == FIELD_LENGTH - FIELD_UNITS(5));
    const int front = (sim.robot.body.x >> 8) + FIELD_UNITS(9);
    assert(abs(front - (FIELD_LENGTH - FIELD_UNITS(10))) <= 2);

    /* Clamped behind the robot, loaded with a ring and dropped in the corner: 2 for the ring, 5 for the goal. */
    begin(0);
    put(60, 24, 0);
    piece(0, KIND_GOAL, 48, 24);
    piece(1, KIND_RING, 74, 40);
    assert(sim_special(&sim) && sim.robot.goal == &sim.piece[0]);
    put(56, 40, 0);
    run((drive_t){ .y = 1 }, 12);
    assert(sim.piece[0].load == 1 && sim.piece[1].state == PIECE_NONE && sim.match.score[0] == 2);
    put(40, 20, 0);
    run((drive_t){ 0 }, 1);
    assert(sim_special(&sim) && !sim.robot.goal);
    run((drive_t){ 0 }, 20);
    assert(sim.piece[0].state == PIECE_RESTING && sim.match.score[0] == 7);

    /* What leaves the corner does not count any more. */
    piece(0, KIND_GOAL, 100, 100);
    run((drive_t){ 0 }, 1);
    assert(sim.match.score[0] == 0);
}

static void test_climb(void)
{
    begin(0);
    put(20, 100, 0);
    assert(!sim_special(&sim)); /* nothing there */
    put(58, 72, 0);
    assert(sim_special(&sim) && sim.robot.climbed);
    const body_t before = sim.robot.body;
    run((drive_t){ .x = 1, .y = 1, .turn = 1, .shoot = true }, 40);
    assert(sim.robot.body.x == before.x && sim.robot.body.y == before.y && sim.robot.body.heading == before.heading);
    assert(sim.match.score[0] == 10);
}

/* Random driving: nothing is lost, or ends up in a structure or outside the field. */
static void test_random(void)
{
    for (int match = 0; match < 100; match++) {
        drive_t drive = { 0 };
        sim_reset(&sim, match & 1, &robots[match % ROBOT_COUNT]);
        sim_start(&sim);
        int steps = 0;
        for (; !sim_finished(&sim); steps++) {
            if (rand() % 20 == 0)
                drive = (drive_t){ rand() % 3 - 1, rand() % 3 - 1, rand() % 3 - 1, rand() % 2 };
            if (rand() % 100 == 0) {
                const bool climbed = sim.robot.climbed;
                sim_special(&sim);
                if (!climbed && steps < 1500)
                    sim.robot.climbed = false; /* keep it driving for most of the match */
            }
            sim_step(&sim, &drive);
            int count = sim.robot.balls;
            for (int i = 0; i < PIECES; i++) {
                const piece_t *p = &sim.piece[i];
                count += (p->state != PIECE_NONE) + (p->kind == KIND_GOAL ? p->load : 0);
                if (p->state != PIECE_RESTING)
                    continue;
                assert(p->x >= 0 && p->x >> 8 <= FIELD_LENGTH && p->y >= 0 && p->y >> 8 <= FIELD_WIDTH);
                for (int s = 0; s < FIELD_SOLIDS; s++)
                    assert(abs((p->x >> 8) - sim.solids[s].x) > sim.solids[s].hx || abs((p->y >> 8) - sim.solids[s].y) > sim.solids[s].hy);
            }
            assert(count == PIECES);
            const box_t box = drive_outline(&sim.robot.body, sim.robot.spec->length, sim.robot.spec->width);
            assert(box.x - box_extent_x(&box) >= -1 && box.x + box_extent_x(&box) <= FIELD_LENGTH + 1);
            assert(box.y - box_extent_y(&box) >= -1 && box.y + box_extent_y(&box) <= FIELD_WIDTH + 1);
        }
        assert(steps == 120 * SIM_STEPS_PER_SECOND);
    }
}

int main(void)
{
    test_goals();
    test_climb();
    test_random();
    puts("sim tests passed");
    return 0;
}
