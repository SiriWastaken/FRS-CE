#include "sim.h"

/* Inches per second to position units per step. */
#define SPEED(ips)  ((int)((ips) * 8L * 256 / SIM_STEPS_PER_SECOND))
#define MAX_SPIN    (65536 / SIM_STEPS_PER_SECOND) /* one turn per second */
#define SPIN_ACCEL  (MAX_SPIN / 4)

void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec)
{
    sim->robot = (robot_t){
        .spec = spec,
        .body = { .x = field_x(FIELD_UNITS(60), alliance) << 8, .y = FIELD_WIDTH / 2 << 8,
                  .heading = alliance == ALLIANCE_RED ? 0x8000 : 0 },
        .alliance = alliance,
    };
    sim->match = (match_t){ .phase = MATCH_READY };
    field_solids(sim->solids);
}

void sim_start(sim_t *sim)
{
    match_start(&sim->match);
}

void sim_skip(sim_t *sim)
{
    match_step(&sim->match);
}

bool sim_special(sim_t *sim)
{
    (void)sim;
    return false;
}

bool sim_step(sim_t *sim, const drive_t *drive)
{
    robot_t *robot = &sim->robot;
    const robot_spec_t *spec = robot->spec;

    if (sim_waiting(sim))
        return false;
    match_step(&sim->match);

    int speed = spec->speed * (SPEED(12) / 2) / 5;
    if (drive->x && drive->y)
        speed = speed / 256 * 181; /* same speed on diagonals */
    const body_t old = robot->body;
    drive_move(&robot->body, drive->x * speed, drive->y * speed, drive->turn * MAX_SPIN,
               spec->accel * (SPEED(12) / SIM_STEPS_PER_SECOND), SPIN_ACCEL);
    const bool moved = robot->body.x != old.x || robot->body.y != old.y || robot->body.heading != old.heading;
    if (moved) {
        box_t box = drive_box(&robot->body, spec->length * FIELD_UNITS(0.5), spec->width * FIELD_UNITS(0.5));
        drive_collide(&robot->body, &box, sim->solids, FIELD_SOLIDS);
    }

    /* Your game goes here: drive->shoot is true while Alpha is held. */

    return moved || sim->match.steps_left % SIM_STEPS_PER_SECOND == 0 || sim_waiting(sim);
}
