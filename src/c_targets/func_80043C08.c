#include "offroad_scheduler_matching.h"

extern s32 D_801038AC;
extern s32 D_800969B4;
extern s32 D_80090488;
extern s32 D_8012C494;
extern s32 D_80103A18;
extern s32 D_8012C504;

void func_80043C08(s32 screenX, s32 screenY, s32 phaseOffset, s32 transformState,
                   s32 originX, s32 originY) {
    D_801038AC = screenX;
    D_800969B4 = screenY;
    D_80090488 = phaseOffset;
    D_8012C494 = transformState;
    D_80103A18 = originX;
    D_8012C504 = originY;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
