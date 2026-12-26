#include "robots.h"

#include "drive.h"

const robot_spec_t robots[ROBOT_COUNT] = {
    { "1234A", "Tank", "Example, not a real team", .length = 18, .width = 16, .speed = 50, .accel = 12, .drivetrain = DRIVE_TANK },
    { "98765X", "Tank on omni wheels", "Example, not a real team", .length = 17, .width = 17, .speed = 60, .accel = 14,
      .drivetrain = DRIVE_OMNI },
    { "7000B", "H-drive", "Example, not a real team", .length = 18, .width = 18, .speed = 45, .accel = 10, .drivetrain = DRIVE_SLIDE },
    { "20240", "Mecanum", "Example, not a real team", .length = 18, .width = 17, .speed = 50, .accel = 14, .drivetrain = DRIVE_MECANUM },
    { "42", "Swerve", "Example, not a real team", .turrets = 1, .length = 16, .width = 16, .shape = SHAPE_CHAMFERED,
      .speed = 60, .accel = 16, .drivetrain = DRIVE_SWERVE },
};
