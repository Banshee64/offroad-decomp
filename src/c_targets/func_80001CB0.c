/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 steer;
    s32 throttle;
    s32 brake;
    s32 gear;
} Controls; /* the racer's 0x20 control block */

typedef struct {
    u32 flags;
    u8 pad4[0xD4 - 0x4];
    float unkD4;
    u8 padD8[0xE0 - 0xD8];
    float unkE0;
    u8 padE4[0xE8 - 0xE4];
    float forwardSpeed;
    u8 padEC[0x1E8 - 0xEC];
    u32 unk1E8;
    u8 pad1EC[0x250 - 0x1EC];
    u32 unk250;
    u8 pad254[0x2F4 - 0x254];
} Racer; /* 0x2F4 bytes */

extern float gAiShiftUpSpeed[]; /* shift-up thresholds by gear */
extern float gAiShiftDownSpeed[]; /* shift-down thresholds by gear */

/* Appears to be automatic gear selection: ctrl->gear (1..4) is
   stepped by two threshold tables against racer->unkD4;
   flags 0x2000/0x400 mark up/down steps. */
void AiAutoShift(Racer *racer, Controls *ctrl)
{
    u32 flags = racer->unk1E8 | racer->unk250;

    if (ctrl->gear == 0) {
        ctrl->gear = 1;
    }
    if (flags & 0xC0000000) {
        s32 gear = ctrl->gear;
        float speed = racer->unkD4;

        if (gear < 4 && gAiShiftUpSpeed[gear] < speed) {
            ctrl->gear = gear + 1;
            racer->flags |= 0x2000;
            gear = ctrl->gear;
        }
        if (gear >= 2 && speed < gAiShiftDownSpeed[gear]) {
            ctrl->gear = gear - 1;
            racer->flags |= 0x400;
        }
        if (racer->forwardSpeed < 4.0f && racer->unkE0 < 8.0f) {
            gear = ctrl->gear;
            if (gear >= 2) {
                ctrl->gear = gear - 1;
                racer->flags |= 0x400;
            }
        }
    }
}
