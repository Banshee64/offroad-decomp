/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x14];
    u32 flags;
} Body; /* racer body scene object */

extern s32 gFrameTicks;

/* Scale rate by the frame time; if its magnitude exceeds limit*0.0247, set
   flag in body->flags and halve it. Returns the value scaled by
   0x4E22F983 and clamped to +-683565248. */
s32 BodyAngleStep(u32 flag, float rate, Body *body, float limit_in)
{
    float v = rate * (float)gFrameTicks;
    float limit = limit_in * 0.024680808f;

    if ((v < 0.0f) ? (limit < -v) : (limit < v)) {
        body->flags |= flag;
        v *= 0.5f;
    }
    v *= 683565248.0f;
    if (v > 683565248.0f) {
        v = 683565248.0f;
    } else if (v < -683565248.0f) {
        v = -683565248.0f;
    }
    return (s32)v;
}
