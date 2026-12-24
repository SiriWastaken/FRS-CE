#ifndef SETTINGS_H
#define SETTINGS_H

#include "menu.h"

/* Settings live in the AppVar FRSCECFG. Missing or invalid data leaves the defaults in place. */
void settings_load(app_t *app);
void settings_save(const app_t *app);

#endif
