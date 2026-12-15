/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_draw.h"

/* 1 when all four projected vertices (sx, sy) lie beyond the same
   screen edge (x past +-128 or y past +-100), else 0. */
int GfxQuadOffscreen(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d) {
    int maxX = d->sx, x = a->sx, minX = maxX;
    int maxY, minY, y, yB, yC;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = b->sx;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = c->sx;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    maxY = d->sy;
    y = a->sy;
    minY = maxY;
    if (maxY < y) maxY = y;
    if (y < minY) minY = y;
    yB = b->sy;
    if (maxY < yB) maxY = yB;
    if (yB < minY) minY = yB;
    yC = c->sy;
    if (maxY < yC) maxY = yC;
    if (yC < minY) minY = yC;
    if ((minX > 128) | (maxX < -128) || (minY > 100) | (maxY < -100)) return 1;
    return 0;
}
