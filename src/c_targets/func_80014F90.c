/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

/* 1 when all four projected vertices (words 3/4 screen x/y) lie beyond the same
   screen edge (x past +-128 or y past +-100), else 0. */
int GfxQuadOffscreen(int *a, int *b, int *c, int *d) {
    int maxX = d[3], x = a[3], minX = maxX;
    int maxY, minY, y, yB, yC;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = b[3];
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = c[3];
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    maxY = d[4];
    y = a[4];
    minY = maxY;
    if (maxY < y) maxY = y;
    if (y < minY) minY = y;
    yB = b[4];
    if (maxY < yB) maxY = yB;
    if (yB < minY) minY = yB;
    yC = c[4];
    if (maxY < yC) maxY = yC;
    if (yC < minY) minY = yC;
    if ((minX > 128) | (maxX < -128) || (minY > 100) | (maxY < -100)) return 1;
    return 0;
}
