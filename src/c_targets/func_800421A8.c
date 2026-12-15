/* kmc-flags: -g */
/* Sine and cosine of a 16.16 angle from the quarter-wave table gSinTablePtr,
   by quadrant. The abs forms differ per quadrant as in retail (abs() where
   the result goes to a second index, a ternary where i is updated in place),
   and the sine load comes before the 16383 - i update in the first quadrant,
   which keeps the table base in a0 and j in a3. */
#include "offroad_types.h"
#include "offroad_draw.h"

extern int abs(int);
extern float *gSinTablePtr; /* quarter-wave sine table, 16384 entries */

float AngleSinCos(s32 angle, float *cosOut)
{
    s32 i = angle << 1;
    s32 j;
    float sine;
    float cosine;

    i >>= 17;
    if (angle < 0) {
        if (i > 0) {
            j = abs(i);
            sine = gSinTablePtr[j];
            i = 16383 - i;
            cosine = -gSinTablePtr[i];
            sine = -sine;
        } else {
            i = (i < 0) ? -i : i;
            sine = gSinTablePtr[i];
            sine = -sine;
            i = 16383 - i;
            cosine = gSinTablePtr[i];
        }
    } else if (i >= 0) {
        j = abs(i);
        i = 16383 - i;
        sine = gSinTablePtr[j];
        cosine = gSinTablePtr[i];
    } else {
        i = (i < 0) ? -i : i;
        sine = gSinTablePtr[i];
        i = 16383 - i;
        cosine = -gSinTablePtr[i];
    }
    *cosOut = cosine;
    return sine;
}
