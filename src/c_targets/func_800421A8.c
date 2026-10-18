/* kmc-flags: -g */
/* Sine and cosine of a 16.16 angle from the quarter-wave table D_8007F668,
   by quadrant. The abs forms differ per quadrant as in retail (abs() where
   the result goes to a second index, a ternary where i is updated in place),
   and the sine load comes before the 16383 - i update in the first quadrant,
   which keeps the table base in a0 and j in a3. */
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
            s = D_8007F668[j];
            i = 16383 - i;
            c = -D_8007F668[i];
            s = -s;
        } else {
            i = (i < 0) ? -i : i;
            s = D_8007F668[i];
            s = -s;
            i = 16383 - i;
            c = D_8007F668[i];
        }
    } else if (i >= 0) {
        j = abs(i);
        i = 16383 - i;
        s = D_8007F668[j];
        c = D_8007F668[i];
    } else {
        i = (i < 0) ? -i : i;
        s = D_8007F668[i];
        i = 16383 - i;
        c = -D_8007F668[i];
    }
    *cosOut = c;
    return s;
}
