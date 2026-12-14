/* kmc-flags: -g */
#include "offroad_racer.h"

extern float gCollTmp4;
extern float gCollTmp5;
extern float gCollTmp6;
extern float gCollTmp7;
extern float gCollTmp8;
extern s32 AngleAtan2(float, float);
extern float AngleSinCos(s32, float *);

/* Compare the direction from other to racer with other's heading and return 1
   when they are within ~22.5 degrees (|cos| > 0.9239, ahead or behind), else 0.
   Returns 0 when racer's helmetValue is set, or when other faces away from racer
   and their speeds are less than 39.1 apart. */
s32 RacerHitInline(Racer *racer, Racer *other)
{
    s32 n = 0;

    if (racer->helmetValue != 0) {
        goto fail;
    }
    gCollTmp8 = racer->speed - other->speed;
    gCollTmp4 = AngleSinCos(AngleAtan2(racer->pos.x - other->pos.x, racer->pos.z - other->pos.z), &gCollTmp5);
    gCollTmp6 = AngleSinCos(other->heading, &gCollTmp7);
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
