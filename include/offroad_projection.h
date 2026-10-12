#ifndef OFFROAD_PROJECTION_H
#define OFFROAD_PROJECTION_H

#include "offroad_types.h"

/* First three words are temporary floats, then five words become signed integers.
 * Word five is not written by 80017370; its wider ownership is still unknown. */
typedef union {
    float f[6];
    s32 i[6];
} OffroadProjectedRecord;

extern float D_80103BB8[3][4], D_80102070[3][4];
extern float *D_8007F7D4;
extern OffroadProjectedRecord *D_8007F7D0;
extern void func_8001317C(float (*)[4], float (*)[4], float (*)[4]);
extern void func_80017370(float (*)[4], float **, int, OffroadProjectedRecord **);
extern void func_8001328C(float, float *, float (*)[4], int, int, int);

#endif
