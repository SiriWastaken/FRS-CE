#include <assert.h>
#include <stdio.h>

#include "sim.h"

static sim_t sim;

int main(void)
{
    for (int a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
        for (int i = 0; i < ROBOT_COUNT; i++) {
            /* The block stops the robot. */
            sim_reset(&sim, a, &robots[i]);
            sim_start(&sim);
            const drive_t ahead = { .x = a == ALLIANCE_RED ? -1 : 1 };
            for (int step = 0; step < 5 * SIM_STEPS_PER_SECOND; step++)
                sim_step(&sim, &ahead);
            const int front = field_x(sim.robot.body.x >> 8, a) + robots[i].length * 4;
            assert(front <= BLOCK_X - BLOCK_HX && front > BLOCK_X - BLOCK_HX - 16);

            /* The match lasts 2:30. */
            int steps = 5 * SIM_STEPS_PER_SECOND;
            for (; !sim_finished(&sim); steps++)
                sim_step(&sim, &ahead);
            assert(steps == 150 * SIM_STEPS_PER_SECOND);
        }
    puts("sim tests passed");
    return 0;
}
