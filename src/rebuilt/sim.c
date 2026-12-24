#include "sim.h"

#include <stdlib.h>

/* Inches per second to position units per step. */
#define SPEED(ips)  ((int)((ips) * 8L * 256 / SIM_STEPS_PER_SECOND))

/* Tuning shared by every robot. The rest comes from its spec. */
#define MAX_SPIN    (65536 / SIM_STEPS_PER_SECOND) /* one turn per second */
#define SPIN_ACCEL  (MAX_SPIN / 4)

#define MOVING_SPEED SPEED(12)
#define MISS_OFFSET  FIELD_UNITS(36) /* lands beside the hub */
#define AIMED        12              /* fires within about 3 degrees: the sine, times 256 */
#define SHOT_SPEED   (300 * 8 / SIM_STEPS_PER_SECOND) /* field units per step: 300 in/s across the ground */
#define PASS_X       FIELD_UNITS(80) /* passes land this far from the robot's own wall */
#define PRELOAD      8
#define CHUTE_FUEL   24

static box_t robot_box(const robot_t *robot)
{
    return drive_box(&robot->body, robot->spec->length * FIELD_UNITS(0.5), robot->spec->width * FIELD_UNITS(0.5));
}

void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec)
{
    const bool red = alliance == ALLIANCE_RED;
    /* Front bumper on the starting line, in front of a bump. */
    const int x = FIELD_UNITS(158) - spec->length * FIELD_UNITS(0.5), y = FIELD_UNITS(98.8);

    sim->robot = (robot_t){
        .spec = spec,
        .body = { .x = (red ? FIELD_LENGTH - x : x) << 8, .y = (red ? FIELD_WIDTH - y : y) << 8, .heading = red ? 0x8000 : 0 },
        .alliance = alliance,
        .fuel = PRELOAD,
    };
    sim->chute[0] = sim->chute[1] = CHUTE_FUEL;
    sim->tick = 0;
    sim->match = (match_t){ .phase = MATCH_READY };

    box_t *solid = sim->solids;
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        field_element_t element = field_elements[i];
        if (element.kind == FIELD_TOWER_BASE)
            /* The uprights and the supports behind them. The 32.25 in gap is too narrow for a robot. */
            element.rect = (field_rect_t){ 0, element.rect.y0 + FIELD_UNITS(1.875), FIELD_UNITS(43.5),
                                           element.rect.y1 - FIELD_UNITS(1.875) };
        else if (element.kind != FIELD_HUB && element.kind != FIELD_TRENCH_BASE && element.kind != FIELD_TRENCH_ARM)
            continue;
        for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
            field_rect_t r = field_rect(&element, a);
            *solid++ = (box_t){ (r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2, (r.x1 - r.x0) / 2, (r.y1 - r.y0) / 2, 256, 0 };
        }
    }
    fuel_reset(&sim->fuel, sim->solids);
}

void sim_start(sim_t *sim)
{
    match_start(&sim->match);
}

void sim_skip(sim_t *sim)
{
    match_step(&sim->match, fuel_random(&sim->fuel, 2));
}

static bool on_bump(const robot_t *robot)
{
    int x = robot->body.x >> 8, y = robot->body.y >> 8;
    if (x > FIELD_LENGTH / 2) { /* red is blue turned around */
        x = FIELD_LENGTH - x;
        y = FIELD_WIDTH - y;
    }
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        const field_rect_t *r = &field_elements[i].rect;
        if (field_elements[i].kind == FIELD_BUMP && x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1)
            return true;
    }
    return false;
}

/* Where to shoot from here. In its own alliance zone the robot shoots at its hub. Elsewhere that is not
   allowed (G407), so it passes straight back towards the zone. Returns true for the hub. */
static bool find_target(const robot_t *robot, int *dx, int *dy)
{
    const bool red = robot->alliance == ALLIANCE_RED;
    const box_t box = robot_box(robot);
    const int from_wall = red ? FIELD_LENGTH - box.x : box.x;
    const bool at_hub = from_wall - box_extent_x(&box) < FIELD_UNITS(158.6);

    if (at_hub) {
        *dx = FIELD_UNITS(182.11) - from_wall;
        *dy = FIELD_WIDTH / 2 - box.y;
    } else {
        int range = robot->spec->pass_range * FIELD_UNITS(12);
        *dx = PASS_X - from_wall;
        *dy = 0;
        if (*dx < -range)
            *dx = -range;
    }
    if (red)
        *dx = -*dx;
    return at_hub;
}

static int distance_to(int dx, int dy)
{
    int ax = abs(dx), ay = abs(dy);
    return ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8; /* within 7% */
}

/* Turn rate that brings the robot's front round to (dx, dy) without overshoot. *aimed is set once it is there. */
static int aim_spin(const robot_t *robot, int dx, int dy, bool *aimed)
{
    int c = trig_cos(robot->body.heading), s = trig_sin(robot->body.heading);
    int distance = distance_to(dx, dy);
    int sine = distance ? (c * dy - s * dx) / distance : 0;

    if (c * dx + s * dy < 0) { /* facing away */
        *aimed = false;
        return sine < 0 ? -MAX_SPIN : MAX_SPIN;
    }
    *aimed = abs(sine) <= AIMED;
    return abs(sine) <= 1 ? 0 : sine * 10; /* one quarter of the error per step */
}

/* Fires one fuel at the target. Returns false if too many are already moving.
   ponytail: turrets turn instantly and shots are led perfectly, so only the spec's moving_hits costs accuracy. */
static bool shoot(sim_t *sim, robot_t *robot, int dx, int dy, bool at_hub)
{
    fuel_t *fuel = &sim->fuel;
    const int out = robot->alliance == ALLIANCE_RED ? -1 : 1;

    if (at_hub && abs(robot->body.vx) + abs(robot->body.vy) > MOVING_SPEED && fuel_random(fuel, 100) >= robot->spec->moving_hits)
        dy += dy < 0 ? MISS_OFFSET : -MISS_OFFSET; /* short of the hub, on the robot's side */

    int distance = distance_to(dx, dy);
    int scatter = distance / 16; /* always inside the hub opening from the alliance zone */
    dx += fuel_random(fuel, 2 * scatter + 1) - scatter;
    dy += fuel_random(fuel, 2 * scatter + 1) - scatter;
    if (at_hub && dx * out < 8)
        dx = 8 * out; /* from beside the hub, stay on the open side of its net */

    uint8_t flight = distance / SHOT_SPEED + 1;
    if (!fuel_launch(fuel, robot->body.x, robot->body.y, (dx << 8) / flight, (dy << 8) / flight, flight))
        return false;
    robot->fuel--;
    robot->shot_wait += SIM_STEPS_PER_SECOND;
    return true;
}

static void move_robot(sim_t *sim, robot_t *robot, const drive_t *drive)
{
    const robot_spec_t *spec = robot->spec;
    const int accel = spec->accel * (SPEED(12) / SIM_STEPS_PER_SECOND);
    int speed = spec->speed * (SPEED(12) / 2) / 5;
    if (on_bump(robot))
        speed = speed / 5 * 3;
    if (drive->x && drive->y)
        speed = speed / 256 * 181; /* same speed on diagonals */

    int spin = drive->turn * MAX_SPIN, dx = 0, dy = 0;
    bool aimed = drive->shoot, at_hub = false;
    if (drive->shoot) {
        at_hub = find_target(robot, &dx, &dy);
        if (!spec->turrets) {
            int auto_spin = aim_spin(robot, dx, dy, &aimed);
            if (!drive->turn) /* the turn keys always win */
                spin = auto_spin;
        }
    }
    robot->shot_wait = robot->shot_wait > spec->fire_rate ? robot->shot_wait - spec->fire_rate : 0;
    while (robot->shot_wait < spec->fire_rate && aimed && robot->fuel) /* fast shooters fire twice in a step */
        if (!shoot(sim, robot, dx, dy, at_hub))
            break;

    drive_move(&robot->body, drive->x * speed, drive->y * speed, spin, accel, SPIN_ACCEL);
}

uint8_t sim_capacity(const robot_t *robot)
{
    return robot->raised ? robot->spec->capacity : robot->spec->capacity - robot->spec->hopper;
}

hopper_t sim_hopper(const sim_t *sim)
{
    const robot_t *robot = &sim->robot;
    const box_t box = robot_box(robot);
    contact_t hit;

    if (!robot->spec->hopper)
        return HOPPER_NONE;
    if (robot->raised)
        return robot->fuel > robot->spec->capacity - robot->spec->hopper ? HOPPER_TOO_FULL : HOPPER_FREE;
    for (uint8_t i = FUEL_SOLIDS; i < SIM_SOLIDS; i++)
        if (boxes_collide(&box, &sim->solids[i], &hit))
            return HOPPER_UNDER_TRENCH;
    return HOPPER_FREE;
}

bool sim_toggle_hopper(sim_t *sim)
{
    if (!match_enabled(&sim->match) || sim_hopper(sim) != HOPPER_FREE)
        return false;
    sim->robot.raised = !sim->robot.raised;
    return true;
}

/* Always intaking: fuel at the front goes in, as fast as the intake allows, until the robot is full. */
static void collect_fuel(sim_t *sim, robot_t *robot, box_t box, const body_t *old, bool moved)
{
    uint8_t room = sim_capacity(robot) - robot->fuel;

    robot->intake_room += robot->spec->intake_rate;
    if (robot->intake_room > 5 * SIM_STEPS_PER_SECOND - 1)
        robot->intake_room = 5 * SIM_STEPS_PER_SECOND - 1; /* at most 4 in one step */
    if (room > robot->intake_room / SIM_STEPS_PER_SECOND)
        room = robot->intake_room / SIM_STEPS_PER_SECOND;
    uint8_t taken = 0;
    if (moved) { /* also half way: in a whole step, fuel at the side could get past the bumper and into the intake */
        const body_t *now = &robot->body;
        const body_t half = { .x = (old->x + now->x) / 2, .y = (old->y + now->y) / 2,
                              .heading = old->heading + (int16_t)(now->heading - old->heading) / 2 };
        const box_t between = drive_box(&half, box.hx, box.hy);
        taken = fuel_sweep(&sim->fuel, &between, room, true, sim->solids);
    }
    taken += fuel_sweep(&sim->fuel, &box, room - taken, moved, sim->solids);
    robot->fuel += taken;
    robot->intake_room -= taken * SIM_STEPS_PER_SECOND;

    /* The human player feeds a robot that parks at its own outpost. */
    bool red = robot->alliance == ALLIANCE_RED;
    int from_wall = red ? FIELD_LENGTH - box.x : box.x;
    int across = (red ? FIELD_WIDTH - box.y : box.y) - FIELD_UNITS(26.22);
    if (sim->tick % 2 == 0 && sim->chute[robot->alliance] && robot->fuel < sim_capacity(robot) &&
        from_wall < box_reach(&box) && abs(across) < FIELD_UNITS(16)) {
        sim->chute[robot->alliance]--;
        robot->fuel++;
    }
}

static bool body_moved(const body_t *now, const body_t *old)
{
    return now->x != old->x || now->y != old->y || now->heading != old->heading;
}

bool sim_step(sim_t *sim, const drive_t *drive)
{
    static const drive_t stop;
    match_t *match = &sim->match;
    robot_t *robot = &sim->robot;
    const uint8_t solids = robot->spec->tall || robot->raised ? SIM_SOLIDS : FUEL_SOLIDS;

    if (match->phase == MATCH_READY || match->phase == MATCH_DONE)
        return false;
    sim->tick++;
    sim_skip(sim);

    const body_t old = robot->body;
    const uint8_t held = robot->fuel;
    move_robot(sim, robot, match_enabled(match) ? drive : &stop);
    /* A robot that has not moved is already clear of everything. */
    box_t box = robot_box(robot);
    if (body_moved(&robot->body, &old))
        drive_collide(&robot->body, &box, sim->solids, solids);
    const bool moved = body_moved(&robot->body, &old); /* not when it is pressed against a wall */
    collect_fuel(sim, robot, box, &old, moved);

    uint8_t scored[2] = { 0, 0 };
    fuel_step(&sim->fuel, sim->solids, scored);
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
        while (scored[a]--)
            match_add_fuel(match, a);
    return moved || robot->fuel != held || sim->fuel.moving_count || match->steps_left % SIM_STEPS_PER_SECOND == 0;
}
