#include "settings.h"

#include <fileioc.h>

#define APPVAR_NAME "FRSCECFG"
#define FORMAT_VERSION 1

void settings_load(app_t *app)
{
    uint8_t data[2];
    uint8_t file = ti_Open(APPVAR_NAME, "r");
    if (!file)
        return;
    if (ti_GetSize(file) == sizeof data && ti_Read(data, sizeof data, 1, file) == 1 &&
        data[0] == FORMAT_VERSION && data[1] <= ALLIANCE_RED)
        app->alliance = (alliance_t)data[1];
    ti_Close(file);
}

void settings_save(const app_t *app)
{
    const uint8_t data[2] = { FORMAT_VERSION, (uint8_t)app->alliance };
    uint8_t file = ti_Open(APPVAR_NAME, "w");
    if (!file)
        return; /* No free RAM: the choice still applies until the program exits. */
    ti_Write(data, sizeof data, 1, file);
    ti_Close(file);
}
