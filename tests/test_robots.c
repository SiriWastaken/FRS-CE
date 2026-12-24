#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sim.h"

static sim_t sim;

int main(void)
{
    for (int i = 0; i < ROBOT_COUNT; i++) {
        const robot_spec_t *r = &robots[i];
        assert(r->speed && r->accel && r->intake_rate && r->capacity && r->moving_hits <= 100 && r->pass_range);
        assert(r->fire_rate && r->fire_rate <= 2 * SIM_STEPS_PER_SECOND);
        assert(r->length >= 28 && r->length <= 40 && r->width >= 28 && r->width <= 40); /* tests/test_sim.c drives up to 40 */
        assert(r->hopper < r->capacity && !(r->hopper && r->tall));
        for (int j = 0; j < i; j++)
            assert(strcmp(r->team, robots[j].team));

        /* It starts clear of everything on the starting line, and scores its preload from there. */
        for (int side = 0; side < 2; side++) {
            sim_reset(&sim, side, r);
            sim_start(&sim);
            int x = sim.robot.body.x, y = sim.robot.body.y;
            sim_step(&sim, &(drive_t){ 0 });
            assert(sim.robot.body.x == x && sim.robot.body.y == y);
            for (int step = 0; step < 6 * SIM_STEPS_PER_SECOND; step++)
                sim_step(&sim, &(drive_t){ .shoot = true });
            assert(sim.robot.fuel == 0 && sim.match.score[side] == 8);
        }
    }
    printf("%d robots passed\n", ROBOT_COUNT);
    return 0;
}
