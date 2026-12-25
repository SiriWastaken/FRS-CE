#include "sim.h"

#include <stdlib.h>

#include "aim.h"

/* Inches per second to position units per step. */
#define SPEED(ips)  ((int)((ips) * 8L * 256 / SIM_STEPS_PER_SECOND))

/* Tuning shared by every robot. The rest comes from its spec. */
#define MAX_SPIN     (65536 / SIM_STEPS_PER_SECOND) /* one turn per second */
#define SPIN_ACCEL   (MAX_SPIN / 4)
#define MOVING_SPEED SPEED(12)
#define SHOT_SPEED   (480 * 8 / SIM_STEPS_PER_SECOND) /* field units per step: 480 in/s across the ground */
#define MISS_OFFSET  FIELD_UNITS(48) /* hits the wall beside the speaker */
#define NEAR         FIELD_UNITS(4)  /* close enough to the amp or the source to use it */

static box_t robot_box(const robot_t *robot)
{
    return drive_box(&robot->body, robot->spec->length * FIELD_UNITS(0.5), robot->spec->width * FIELD_UNITS(0.5));
}

void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec)
{
    /* Against the subwoofer, facing the field. */
    const int x = SUBWOOFER_X + FIELD_UNITS(1) + spec->length * FIELD_UNITS(0.5);

    sim->robot = (robot_t){
        .spec = spec,
        .body = { .x = field_x(x, alliance) << 8, .y = SPEAKER_Y << 8, .heading = alliance == ALLIANCE_RED ? 0x8000 : 0 },
        .alliance = alliance,
        .note = true,
    };
    sim->source = NOTES_SOURCE;
    sim->match = (match_t){ .phase = MATCH_READY };
    field_solids(sim->solids);
    notes_reset(&sim->notes);
}

void sim_start(sim_t *sim)
{
    match_start(&sim->match);
}

/* The robot parks if it is under its stage when the match is over. */
void sim_skip(sim_t *sim)
{
    const uint8_t phase = sim->match.phase;
    match_step(&sim->match);
    if (phase == MATCH_SETTLE && sim->match.phase == MATCH_DONE) {
        const box_t box = robot_box(&sim->robot);
        if (field_in_stage(&box, sim->robot.alliance))
            sim->match.score[sim->robot.alliance]++;
    }
}

bool sim_special(sim_t *sim)
{
    return match_amplify(&sim->match);
}

/* The speaker seen from the robot, in field units. */
static void to_speaker(const robot_t *robot, int *dx, int *dy)
{
    *dx = field_x(SPEAKER_X, robot->alliance) - (robot->body.x >> 8);
    *dy = SPEAKER_Y - (robot->body.y >> 8);
}

shot_t sim_shot(const sim_t *sim)
{
    const robot_t *robot = &sim->robot;
    const box_t box = robot_box(robot);
    int dx, dy;

    if (box.y + box_extent_y(&box) >= FIELD_WIDTH - NEAR && abs(field_x(box.x, robot->alliance) - AMP_X) <= AMP_HALF)
        return SHOT_AMP;
    to_speaker(robot, &dx, &dy);
    return distance_to(dx, dy) <= robot->spec->range * 48 / 5 /* tenths of a foot to field units */ ? SHOT_SPEAKER : SHOT_PASS;
}

/* Passes land in the robot's own wing. From the opponent's wing that is not allowed (G414), so they stop short of it. */
static void to_pass(const robot_t *robot, int *dx, int *dy)
{
    const box_t box = robot_box(robot);
    const bool far = field_x(box.x, robot->alliance) + box_extent_x(&box) > FIELD_LENGTH - WING_X;
    *dx = field_x(far ? WING_X + FIELD_UNITS(40) : FIELD_UNITS(90), robot->alliance) - box.x;
    *dy = FIELD_WIDTH - FIELD_UNITS(50) - box.y;
}

static void shoot(sim_t *sim, robot_t *robot, shot_t shot, int dx, int dy)
{
    bool scores = shot == SHOT_SPEAKER;

    /* ponytail: turrets turn instantly. */
    const bool moving = abs(robot->body.vx) + abs(robot->body.vy) > MOVING_SPEED;
    if (scores && notes_random(&sim->notes, 100) >= (moving ? robot->spec->moving_hits : robot->spec->accuracy)) {
        scores = false;
        dy += dy < 0 ? MISS_OFFSET : -MISS_OFFSET; /* on the robot's side */
    }
    if (notes_launch(&sim->notes, robot->body.x, robot->body.y, dx, dy, SHOT_SPEED, scores))
        robot->note = false;
}

/* True once Alpha has been held for this kind of shot for so many hundredths of a second. */
static bool held_for(const robot_t *robot, uint8_t hundredths)
{
    return robot->held * 100 >= hundredths * SIM_STEPS_PER_SECOND;
}

static void move_robot(sim_t *sim, robot_t *robot, const drive_t *drive)
{
    const robot_spec_t *spec = robot->spec;
    const int accel = spec->accel * (SPEED(12) / SIM_STEPS_PER_SECOND);
    int speed = spec->speed * (SPEED(12) / 2) / 5;
    if (drive->x && drive->y)
        speed = speed / 256 * 181; /* same speed on diagonals */

    int spin = drive->turn * MAX_SPIN;
    if (drive->shoot && robot->note) {
        const shot_t shot = sim_shot(sim);
        if (shot != robot->aiming)
            robot->held = 0;
        robot->aiming = shot;
        if (robot->held < 255)
            robot->held++;
        if (shot == SHOT_AMP) {
            if (held_for(robot, spec->amp)) {
                match_add_amp(&sim->match, robot->alliance);
                robot->note = false;
            }
        } else {
            int dx, dy;
            bool aimed = true;
            if (shot == SHOT_SPEAKER)
                to_speaker(robot, &dx, &dy);
            else
                to_pass(robot, &dx, &dy);
            if (!spec->turrets) { /* shoots over its back, so that the intake faces the field */
                const int auto_spin = aim_spin(robot->body.heading + 0x8000, dx, dy, MAX_SPIN, &aimed);
                if (!drive->turn) /* the turn keys always win */
                    spin = auto_spin;
            }
            if (aimed && held_for(robot, spec->delay))
                shoot(sim, robot, shot, dx, dy);
        }
    } else {
        robot->held = 0;
    }
    if (robot->wait)
        robot->wait--;
    drive_move(&robot->body, drive->x * speed, drive->y * speed, spin, accel, SPIN_ACCEL);
}

/* The human player hands a note to an empty robot at its source, one a second. */
static bool at_source(const sim_t *sim, const box_t *robot)
{
    box_t source = sim->solids[FIELD_SOLID_SOURCE + sim->robot.alliance];
    contact_t hit;
    source.hy += NEAR;
    return boxes_collide(robot, &source, &hit);
}

static bool body_moved(const body_t *now, const body_t *old)
{
    return now->x != old->x || now->y != old->y || now->heading != old->heading;
}

bool sim_step(sim_t *sim, const drive_t *drive)
{
    static const drive_t stop;
    robot_t *robot = &sim->robot;
    match_t *match = &sim->match;

    if (sim_waiting(sim))
        return false;
    const body_t old = robot->body;
    const bool held = robot->note, amplified = match->amplified;
    sim_skip(sim);
    const bool enabled = match_enabled(match);
    move_robot(sim, robot, enabled ? drive : &stop);

    box_t box = robot_box(robot);
    if (body_moved(&robot->body, &old))
        drive_collide(&robot->body, &box, sim->solids, FIELD_SOLIDS);
    const bool moved = body_moved(&robot->body, &old);

    if (enabled && field_x(box.x, robot->alliance) - box_extent_x(&box) > START_X)
        match_leave(match, robot->alliance);

    if (notes_touch(&sim->notes, &box, enabled && !robot->note)) {
        robot->note = true;
    } else if (enabled && !robot->note && !robot->wait && sim->source && at_source(sim, &box)) {
        sim->source--;
        robot->note = true;
        robot->wait = SIM_STEPS_PER_SECOND;
    }

    const bool flying = notes_moving(&sim->notes);
    for (uint8_t scored = notes_step(&sim->notes, sim->solids); scored; scored--)
        match_add_speaker(match, robot->alliance);
    return moved || flying || robot->note != held || (match->amplified != 0) != amplified ||
           match->steps_left % SIM_STEPS_PER_SECOND == 0 || sim_waiting(sim);
}
