/* Parked non-matching draft (2026-10-12): asm_diff penalty 670.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_80090474;
extern float func_8004239C(s32, float *);

/* Fill a 3x4 matrix: rotation by angle about the second axis (components from
   func_8004239C, the second returned through D_80090474) plus translation. */
void func_80041F50(float *position, s32 angle, float *m)
{
    float a = func_8004239C(angle, &D_80090474);
    float b = D_80090474;
    float zero = 0.0f;
    float x;
    float y;

    m[1] = zero;
    m[0] = b;
    x = position[0];
    y = position[1];
    m[3] = x;
    m[2] = a;
    m[4] = zero;
    m[6] = zero;
    m[9] = zero;
    m[8] = -a;
    m[7] = y;
    m[5] = 1.0f;
    m[10] = b;
    m[11] = position[2];
}
