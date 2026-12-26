#include "game.h"

#include <stddef.h>
#include <ti/sprintf.h>

#include "drive.h"

const game_info_t game_info = {
    .title = "ENGINE SANDBOX",
    .season = "Not a real game",
    .save = "FRSHISBX",
    .play = "PLAY",
    .teamwork = true,
    .about = {
        "FRS-CE for the TI-84 Plus CE",
        "Tests the parts of the engine that",
        "the real games do not use yet.",
        "See games/sandbox/README.md.",
        "Unofficial. Built with the CE C",
        "toolchain.",
    },
};

const game_help_t game_help[] = {
    { "Arrows", "Drive" },
    { "2nd / Mode", "Turn left / right" },
    { "Alpha", "Throw a ball" },
    { "X,T,0,n", "Goal, or climb" },
    { "Zoom", "Change the view" },
    { "Clear", "Quit" },
};

uint8_t game_help_count(const robot_spec_t *spec)
{
    (void)spec;
    return 6;
}

const char *game_stat(uint8_t row, const robot_spec_t *spec, char *value)
{
    static const char *const drivetrains[] = {
        [DRIVE_SWERVE] = "Swerve", [DRIVE_MECANUM] = "Mecanum", [DRIVE_SLIDE] = "H-drive", [DRIVE_TANK] = "Tank", [DRIVE_OMNI] = "Omni tank",
    };
    switch (row) {
    case 0:
        boot_sprintf(value, "%u.%u ft/s", spec->speed / 10u, spec->speed % 10u);
        return "Speed";
    case 1:
        boot_sprintf(value, "%u ft/s2", (unsigned)spec->accel);
        return "Acceleration";
    case 2:
        boot_sprintf(value, "%u x %u in", (unsigned)spec->length, (unsigned)spec->width);
        return "Size";
    case 3:
        boot_sprintf(value, "%s", drivetrains[spec->drivetrain]);
        return "Drivetrain";
    default:
        return NULL;
    }
}

const char *game_phase_name(uint8_t phase)
{
    static const char *const names[] = { "Ready", "Auto", "Driver", "Final" };
    return names[phase];
}

bool game_score_lit(const sim_t *sim, alliance_t alliance)
{
    (void)alliance;
    return sim->robot.climbed;
}

uint16_t game_held(const sim_t *sim)
{
    const robot_t *robot = &sim->robot;
    return robot->balls | (robot->goal ? 16 + robot->goal->load * 32 : 0);
}

bool game_held_text(const sim_t *sim, char *text)
{
    const robot_t *robot = &sim->robot;
    if (robot->goal)
        boot_sprintf(text, "%u/3 Goal:%u", (unsigned)robot->balls, (unsigned)robot->goal->load);
    else
        boot_sprintf(text, "Balls %u/3", (unsigned)robot->balls);
    return robot->goal != NULL;
}

const char *game_note(const sim_t *sim, bool *gold)
{
    *gold = true;
    return sim->robot.climbed ? "Climbed" : NULL;
}
