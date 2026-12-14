#include "offroad_names.h"
/* Dot product of two vectors in the XZ plane (Y ignored). */
float VecDotXZ(float *a, float *b) {
    return a[0] * b[0] + a[2] * b[2];
}
