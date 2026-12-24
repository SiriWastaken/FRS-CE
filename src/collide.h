#ifndef COLLIDE_H
#define COLLIDE_H

#include <stdbool.h>

/* Rotated-rectangle overlap test. Lengths in field units, cos and sin scaled by 256. */

typedef struct {
    int x, y;   /* centre */
    int hx, hy; /* half size */
    int c, s;   /* cos and sin of the heading */
} box_t;

typedef struct {
    int nx, ny; /* unit normal scaled by 256, pointing from b to a */
    int depth;  /* overlap along the normal, rounded up */
} contact_t;

/* A little more than half the diagonal: nothing further from the centre can touch the box. */
int box_reach(const box_t *box);

bool boxes_collide(const box_t *a, const box_t *b, contact_t *contact);

#endif
