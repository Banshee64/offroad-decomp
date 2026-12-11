/* kmc-flags: -g */
#include "offroad_racer.h"

extern float gCollTmp4;
extern float gCollTmp5;
extern float gCollTmp6;
extern float gCollTmp7;
extern float gCollTmp8;
extern s32 AngleAtan2(float, float);
extern float AngleSinCos(s32, float *);

/* Compare the direction from b to a with b's heading and return 1 when
   they are within ~22.5 degrees (|cos| > 0.9239, ahead or behind), else 0.
   Returns 0 when a's helmetValue is set, or when b faces away from a and
   their speeds are less than 39.1 apart. */
s32 RacerHitInline(Racer *a, Racer *b)
{
    s32 n = 0;

    if (a->helmetValue != 0) {
        goto fail;
    }
    gCollTmp8 = a->speed - b->speed;
    gCollTmp4 = AngleSinCos(AngleAtan2(a->pos.x - b->pos.x, a->pos.z - b->pos.z), &gCollTmp5);
    gCollTmp6 = AngleSinCos(b->heading, &gCollTmp7);
    gCollTmp4 = gCollTmp4 * gCollTmp6 + gCollTmp5 * gCollTmp7;
    if (gCollTmp4 < 0.0f) {
        if ((gCollTmp8 = (gCollTmp8 < 0.0f) ? -gCollTmp8 : gCollTmp8) < 39.1111107f) {
        fail:
            return 0;
        }
    }
    if ((gCollTmp4 < 0.0f) ? (0.9239f < -gCollTmp4) : (0.9239f < gCollTmp4)) {
        n++;
    }
    return n;
}
