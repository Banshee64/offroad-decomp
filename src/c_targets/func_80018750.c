/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"

/* Scale rate by the frame time; if its magnitude exceeds limit*0.0247, set
   flag in body->flags and halve it. Returns the value scaled by
   0x4E22F983 and clamped to +-683565248. */
s32 BodyAngleStep(u32 flag, float rate, RacerBody *body, float rawLimit)
{
    float step = rate * (float)gFrameTicks;
    float limit = rawLimit * 0.024680808f;

    if ((step < 0.0f) ? (limit < -step) : (limit < step)) {
        body->flags |= flag;
        step *= 0.5f;
    }
    step *= 683565248.0f;
    if (step > 683565248.0f) {
        step = 683565248.0f;
    } else if (step < -683565248.0f) {
        step = -683565248.0f;
    }
    return (s32)step;
}
