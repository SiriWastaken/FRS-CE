#ifndef PIECES_H
#define PIECES_H

#include "fuel.h"

#define PIECES_MAX_MOVING FUEL_MAX_MOVING

typedef struct {
    uint16_t version;
    uint8_t tiles[FUEL_ROWS][FUEL_COLUMNS];
} pieces_shown_t;

#endif
