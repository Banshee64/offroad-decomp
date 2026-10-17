/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_80090474;
extern float func_8004239C(s32, float *);

/* Fill a 3x4 matrix: rotation by angle about the second axis (components from
   func_8004239C, the second returned through D_80090474) plus translation.
   One float carries position[0], 1.0 and position[2], and a is negated in
   place, as retail allocates them. */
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
    x = 1.0f;
    m[2] = a;
    a = -a;
    m[4] = zero;
    m[6] = zero;
    m[9] = zero;
    m[8] = a;
    m[7] = y;
    m[5] = x;
    x = position[2];
    m[10] = b;
    m[11] = x;
}
