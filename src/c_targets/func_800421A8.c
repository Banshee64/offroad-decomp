/* kmc-flags: -g */
/* Sine and cosine of a 16.16 angle from the quarter-wave table gSinTablePtr,
   by quadrant. The abs forms differ per quadrant as in retail (abs() where
   the result goes to a second index, a ternary where i is updated in place),
   and the sine load comes before the 16383 - i update in the first quadrant,
   which keeps the table base in a0 and j in a3. */
#include "offroad_types.h"

extern int abs(int);
extern float *gSinTablePtr; /* quarter-wave sine table, 16384 entries */

float AngleSinCos(s32 angle, float *cosOut)
{
    s32 i = angle << 1;
    s32 j;
    float s;
    float c;

    i >>= 17;
    if (angle < 0) {
        if (i > 0) {
            j = abs(i);
            s = gSinTablePtr[j];
            i = 16383 - i;
            c = -gSinTablePtr[i];
            s = -s;
        } else {
            i = (i < 0) ? -i : i;
            s = gSinTablePtr[i];
            s = -s;
            i = 16383 - i;
            c = gSinTablePtr[i];
        }
    } else if (i >= 0) {
        j = abs(i);
        i = 16383 - i;
        s = gSinTablePtr[j];
        c = gSinTablePtr[i];
    } else {
        i = (i < 0) ? -i : i;
        s = gSinTablePtr[i];
        i = 16383 - i;
        c = -gSinTablePtr[i];
    }
    *cosOut = c;
    return s;
}
