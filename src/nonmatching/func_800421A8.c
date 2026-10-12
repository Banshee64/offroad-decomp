#include "offroad_scheduler_matching.h"

extern float *D_8007F668;

/* Resolve a phase into sine and cosine values from the shared quarter-wave table. */
float func_800421A8(s32 phase, float *sineOut)
{
    s32 index = (phase << 1) >> 17;
    s32 magnitude;
    float sine;
    float cosine;
    SCHEDULER_RESULT(float, result);

    if (phase < 0) {
        if (index > 0) {
            magnitude = index;
            if (magnitude < 0) {
                magnitude = -magnitude;
            }
            sine = -D_8007F668[0x3FFF - index];
            cosine = -D_8007F668[magnitude];
        } else {
            magnitude = index;
            if (magnitude < 0) {
                magnitude = -magnitude;
            }
            sine = D_8007F668[0x3FFF - magnitude];
            cosine = -D_8007F668[magnitude];
        }
    } else if (index >= 0) {
        magnitude = index;
        if (magnitude < 0) {
            magnitude = -magnitude;
        }
        cosine = D_8007F668[magnitude];
        sine = D_8007F668[0x3FFF - index];
    } else {
        cosine = D_8007F668[-index];
        sine = -D_8007F668[0x3FFF + index];
    }
    *sineOut = sine;
    result = cosine;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
