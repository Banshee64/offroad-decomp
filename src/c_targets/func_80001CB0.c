/* kmc-flags: -g */
#include "offroad_scene.h"

extern float gAiShiftUpSpeed[]; /* shift-up thresholds by gear */
extern float gAiShiftDownSpeed[]; /* shift-down thresholds by gear */

/* Appears to be automatic gear selection: ctrl->gear (1..4) is
   stepped by two threshold tables against racer->wheelRpm;
   flags 0x2000/0x400 mark up/down steps. */
void AiAutoShift(Racer *racer, RacerControls *ctrl)
{
    u32 flags = racer->wheel[2].flags | racer->wheel[3].flags;

    if (ctrl->gear == 0) {
        ctrl->gear = 1;
    }
    if (flags & 0xC0000000) {
        s32 gear = ctrl->gear;
        float speed = racer->wheelRpm;

        if (gear < 4 && gAiShiftUpSpeed[gear] < speed) {
            ctrl->gear = gear + 1;
            racer->flags |= 0x2000;
            gear = ctrl->gear;
        }
        if (gear >= 2 && speed < gAiShiftDownSpeed[gear]) {
            ctrl->gear = gear - 1;
            racer->flags |= 0x400;
        }
        if (racer->forwardSpeed < 4.0f && racer->longAccel < 8.0f) {
            gear = ctrl->gear;
            if (gear >= 2) {
                ctrl->gear = gear - 1;
                racer->flags |= 0x400;
            }
        }
    }
}
