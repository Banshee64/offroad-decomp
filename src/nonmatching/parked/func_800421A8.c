/* PARKED near miss: asm_diff penalty 1005. Remaining: float register choice (retail keeps cos in f0, sin in f2), initial shift register, case-2 abs temp. */
/* kmc-flags: -g */
#include "offroad_types.h"

extern int abs(int);
extern float *D_8007F668; /* quarter-wave sine table, 16384 entries */

float func_800421A8(s32 angle, float *cosOut)
{
    s32 i = angle << 1;
    s32 j;
    float s;
    float c;

    i >>= 17;
    if (angle < 0) {
        if (i > 0) {
            j = abs(i);
            i = 16383 - i;
            c = -D_8007F668[i];
            s = -D_8007F668[j];
        } else {
            i = abs(i);
            s = -D_8007F668[i];
            i = 16383 - i;
            c = D_8007F668[i];
        }
    } else if (i >= 0) {
        j = abs(i);
        i = 16383 - i;
        s = D_8007F668[j];
        c = D_8007F668[i];
    } else {
        i = -i;
        s = D_8007F668[i];
        i = 16383 - i;
        c = -D_8007F668[i];
    }
    *cosOut = c;
    return s;
}
