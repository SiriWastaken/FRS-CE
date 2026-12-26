#include "sim.h"

#include <stddef.h>

const piece_kind_t piece_kinds[KIND_COUNT] = {
    [KIND_BALL] = { .radius = FIELD_UNITS(1.5), .hit = FIELD_UNITS(1) },
    [KIND_RING] = { .radius = FIELD_UNITS(3.5), .hit = FIELD_UNITS(2.5) },
    [KIND_GOAL] = { .radius = FIELD_UNITS(5), .hit = FIELD_UNITS(5), .heavy = true },
};

/* The engine reads and moves the pieces through this. */
loose_t sim_loose(const sim_t *sim)
{
    return (loose_t){ (piece_t *)sim->piece, PIECES, piece_kinds };
}

void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec)
{
    sim->robot = (robot_t){
        .spec = spec,
        .body = { .x = field_x(FIELD_UNITS(20), alliance) << 8, .y = field_y(FIELD_UNITS(60), alliance) << 8,
                  .heading = alliance == ALLIANCE_RED ? 0x8000 : 0 },
        .alliance = alliance,
    };
    sim->match = (match_t){ .phase = MATCH_READY };
    field_solids(sim->solids);

    piece_t *piece = sim->piece;
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
        *piece++ = (piece_t){ PIECE_RESTING, .kind = KIND_GOAL, .x = field_x(FIELD_UNITS(48), a) << 8, .y = field_y(FIELD_UNITS(100), a) << 8 };
    for (uint8_t i = 0; piece < sim->piece + PIECES; i++)
        for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++, piece++)
            *piece = (piece_t){ PIECE_RESTING, .kind = i % 2 ? KIND_RING : KIND_BALL,
                                .x = field_x(FIELD_UNITS(45) + i % 4 * FIELD_UNITS(6), a) << 8,
                                .y = field_y(FIELD_UNITS(48) + i / 4 * FIELD_UNITS(16), a) << 8 };
}

void sim_start(sim_t *sim)
{
    match_start(&sim->match);
}

void sim_skip(sim_t *sim)
{
    match_step(&sim->match);
}

static int behind(const robot_t *robot)
{
    return -(robot->spec->length * FIELD_UNITS(0.5) + FIELD_UNITS(2));
}

bool sim_special(sim_t *sim)
{
    robot_t *robot = &sim->robot;
    const field_rect_t climb = field_climb();
    const box_t box = drive_outline(&robot->body, robot->spec->length, robot->spec->width);

    if (sim_waiting(sim) || robot->climbed)
        return false;
    if (robot->goal) {
        robot->goal->state = PIECE_ROLLING; /* the engine moves it out of whatever it is in */
        robot->goal = NULL;
        return true;
    }
    if (box_in_area(&box, &climb)) {
        robot->climbed = true;
        robot->body.vx = robot->body.vy = robot->body.spin = 0;
        return true;
    }
    const loose_t loose = sim_loose(sim);
    robot->goal = loose_reach(&loose, &robot->body, behind(robot), FIELD_UNITS(8));
    if (robot->goal)
        loose_carry(robot->goal, &robot->body, behind(robot));
    return robot->goal != NULL;
}

/* Points for where everything is now. */
static uint16_t count_points(const sim_t *sim)
{
    const loose_t loose = sim_loose(sim);
    const field_rect_t corner = field_corner(sim->robot.alliance);
    uint16_t points = loose_in_area(&loose, KIND_BALL, &corner) + 3 * loose_in_area(&loose, KIND_RING, &corner) +
                      5 * loose_in_area(&loose, KIND_GOAL, &corner);

    for (uint8_t i = 0; i < GOALS; i++)
        points += 2 * sim->piece[i].load;
    return sim->robot.climbed ? points + 10 : points;
}

bool sim_step(sim_t *sim, const drive_t *drive)
{
    static const drive_t stop;
    robot_t *robot = &sim->robot;
    const robot_spec_t *spec = robot->spec;
    const loose_t loose = sim_loose(sim);

    if (sim_waiting(sim))
        return false;
    match_step(&sim->match);
    if (robot->climbed)
        drive = &stop;

    const body_t old = robot->body;
    drive_robot(&robot->body, spec->drivetrain, drive, drive_speed(spec->speed), drive_accel(spec->accel),
                drive_turn(drive, spec->drivetrain) * DRIVE_MAX_SPIN);
    box_t box = drive_outline(&robot->body, spec->length, spec->width);
    bool changed = loose_shove(&loose, &robot->body, &box, sim->solids, FIELD_SOLIDS);
    changed |= drive_settle(&robot->body, &old, &box, sim->solids, FIELD_SOLIDS);

    /* Balls go into the robot. Rings go through it onto the goal, if it has one. */
    const uint8_t wanted = (robot->balls < MAX_BALLS && !robot->climbed) << KIND_BALL | (robot->goal != NULL) << KIND_RING;
    const piece_t *taken = loose_touch(&loose, &box, wanted);
    if (taken && taken->kind == KIND_BALL)
        robot->balls++;
    else if (taken)
        robot->goal->load++;
    changed |= taken != NULL;

    if (robot->wait)
        robot->wait--;
    if (drive->shoot && robot->balls && !robot->wait) {
        const int c = trig_cos(robot->body.heading), s = trig_sin(robot->body.heading), range = FIELD_UNITS(48);
        if (loose_launch(&loose, KIND_BALL, robot->body.x + box.hx * c, robot->body.y + box.hx * s, (range * c) >> 8,
                         (range * s) >> 8, FIELD_UNITS(10), false)) {
            robot->balls--;
            robot->wait = SIM_STEPS_PER_SECOND / 4;
        }
    }

    uint8_t scored[KIND_COUNT] = { 0 }; /* nothing here scores by landing */
    changed |= loose_moving(&loose);
    loose_step(&loose, sim->solids, FIELD_SOLIDS, scored);
    if (robot->goal)
        loose_carry(robot->goal, &robot->body, behind(robot));

    const uint16_t points = count_points(sim);
    changed |= points != sim->match.score[robot->alliance];
    sim->match.score[robot->alliance] = points;
    return changed || sim->match.steps_left % SIM_STEPS_PER_SECOND == 0 || sim_waiting(sim);
}
