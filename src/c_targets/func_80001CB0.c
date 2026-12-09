/* kmc-flags: -g */
#include "offroad_types.h"
extern float gAiShiftUpSpeed[]; /* shift-up thresholds by gear */
extern float gAiShiftDownSpeed[]; /* shift-down thresholds by gear */

/* Appears to be automatic gear selection: state[3] acts as a gear (1..4)
   stepped by two threshold tables against object float 53;
   flags 0x2000/0x400 mark up/down steps. */
void AiAutoShift(u32 *object, s32 *state)
{
    u32 flags = object[122] | object[148];

    if (state[3] == 0) {
        state[3] = 1;
    }
    if (flags & 0xC0000000) {
        s32 gear = state[3];
        float speed = ((float *)object)[53];

        if (gear < 4 && gAiShiftUpSpeed[gear] < speed) {
            state[3] = gear + 1;
            object[0] |= 0x2000;
            gear = state[3];
        }
        if (gear >= 2 && speed < gAiShiftDownSpeed[gear]) {
            state[3] = gear - 1;
            object[0] |= 0x400;
        }
        if (((float *)object)[58] < 4.0f && ((float *)object)[56] < 8.0f) {
            gear = state[3];
            if (gear >= 2) {
                state[3] = gear - 1;
                object[0] |= 0x400;
            }
        }
    }
}
