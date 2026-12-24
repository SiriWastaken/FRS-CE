#ifndef RENDER_H
#define RENDER_H

#include "menu.h"

/* The only module that draws. */
void render_begin(void);
void render_end(void);

/* Draws the current screen to the back buffer and shows it. */
void render_app(const app_t *app);

#endif
