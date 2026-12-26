#include "sim.h"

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

    const body_t old = robot->body;
    drive_robot(&robot->body, spec->drivetrain, drive, drive_speed(spec->speed), drive_accel(spec->accel),
                drive_turn(drive, spec->drivetrain) * DRIVE_MAX_SPIN);
    box_t box = drive_outline(&robot->body, spec->length, spec->width);
    const bool moved = drive_settle(&robot->body, &old, &box, sim->solids, FIELD_SOLIDS);

    /* Your game goes here: drive->shoot is true while Alpha is held. */

    return moved || sim->match.steps_left % SIM_STEPS_PER_SECOND == 0 || sim_waiting(sim);
}
