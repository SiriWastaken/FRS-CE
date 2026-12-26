#include "game.h"

#include <stddef.h>
#include <ti/sprintf.h>

const game_info_t game_info = {
    .title = "REBUILT",
    .season = "2026 season",
    .save = "FRSHIREB",
    .play = "PLAY REBUILT",
    .about = {
        "FRS-CE for the TI-84 Plus CE",
        "A native, offline take on the FRS",
        "Simulator (frsim.com) for the 2026",
        "FRC game, REBUILT.",
        "Unofficial. Built with the CE C",
        "toolchain.",
    },
};

const game_help_t game_help[] = {
    { "Arrows", "Drive" },
    { "2nd / Mode", "Turn left / right" },
    { "Alpha (hold)", "Shoot, or pass" },
    { "Zoom", "Change the view" },
    { "Clear", "Quit" },
    { "X,T,0,n", "Hopper up / down" },
};

uint8_t game_help_count(const robot_spec_t *spec)
{
    return spec->hopper ? 6 : 5;
}

const char *game_stat(uint8_t row, const robot_spec_t *spec, char *value)
{
    switch (row) {
    case 0:
        boot_sprintf(value, "%u.%u ft/s", spec->speed / 10u, spec->speed % 10u);
        return "Speed";
    case 1:
        boot_sprintf(value, "%u ft/s2", (unsigned)spec->accel);
        return "Acceleration";
    case 2:
        boot_sprintf(value, "%u lb", (unsigned)spec->push);
        return "Push";
    case 3:
        boot_sprintf(value, "%u /s", (unsigned)spec->fire_rate);
        return "Fire rate";
    case 4:
        boot_sprintf(value, "%u /s", (unsigned)spec->intake_rate);
        return "Intake";
    case 5:
        if (spec->hopper)
            boot_sprintf(value, "%u-%u fuel", (unsigned)(spec->capacity - spec->hopper), (unsigned)spec->capacity);
        else
            boot_sprintf(value, "%u fuel", (unsigned)spec->capacity);
        return "Capacity";
    case 6:
        boot_sprintf(value, "%u%%", (unsigned)spec->moving_hits);
        return "Shoot on move";
    case 7:
        boot_sprintf(value, "%s%s", spec->turrets ? "Turret" : "Chassis", spec->guesses & GUESS_AIM ? " *" : "");
        return "Aims with";
    case 8:
        boot_sprintf(value, "%u ft%s", (unsigned)spec->pass_range, spec->guesses & GUESS_PASS ? " *" : "");
        return "Pass range";
    case 9:
        boot_sprintf(value, "%u x %u in%s", (unsigned)spec->length, (unsigned)spec->width, spec->guesses & GUESS_SIZE ? " *" : "");
        return "Size";
    case 10:
        boot_sprintf(value, "%s%s", spec->tall ? "Too tall" : spec->hopper ? "Hopper down" : "Fits", spec->guesses & GUESS_TRENCH ? " *" : "");
        return "Trench";
    default:
        return NULL;
    }
}

const char *game_phase_name(uint8_t phase)
{
    static const char *const names[] = {
        "Ready", "Auto", "Auto", "Transition", "Shift 1", "Shift 2", "Shift 3", "Shift 4", "End game", "Final", "Final",
    };
    return names[phase];
}

bool game_score_lit(const sim_t *sim, alliance_t alliance)
{
    return match_hub_active(&sim->match, alliance);
}

uint16_t game_held(const sim_t *sim)
{
    return sim->robot.fuel << 8 | sim_capacity(&sim->robot);
}

bool game_held_text(const sim_t *sim, char *text)
{
    const uint8_t capacity = sim_capacity(&sim->robot);
    boot_sprintf(text, "Fuel %u/%u", (unsigned)sim->robot.fuel, (unsigned)capacity);
    return sim->robot.fuel == capacity;
}

const char *game_note(const sim_t *sim, bool *gold)
{
    *gold = sim->robot.raised;
    switch (sim_hopper(sim)) {
    case HOPPER_NONE:         return NULL;
    case HOPPER_TOO_FULL:     return "Hopper up: too full to lower";
    case HOPPER_UNDER_TRENCH: return "Hopper down: under trench";
    default:                  return *gold ? "Hopper up" : "Hopper down";
    }
}
