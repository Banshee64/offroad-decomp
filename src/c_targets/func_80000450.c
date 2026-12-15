#include "offroad_racer.h"
/* Dot product of two vectors in the XZ plane (Y ignored). */
float VecDotXZ(RacerVec3 *a, RacerVec3 *b) {
    return a->x * b->x + a->z * b->z;
}
