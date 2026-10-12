#include "offroad_scheduler_matching.h"

/* Reject only when all four projected vertices are beyond one screen edge. */
int func_80014F90(int *a, int *b, int *c, int *d) {
    int maxX = d[3], x = a[3], minX = maxX;
    int maxY, minY, y, yB, yC;
    SCHEDULER_RESULT(int, result);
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
    if ((minX > 128) | (maxX < -128)) goto outside;
    if ((minY > 100) | (maxY < -100)) goto outside;
    result = 0;
    SCHEDULER_RETURN_BARRIER(result);
    goto done;
outside:
    result = 1;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
