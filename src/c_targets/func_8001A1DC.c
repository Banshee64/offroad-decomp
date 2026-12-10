/* kmc-flags: -g */
#include "offroad_scene.h"

struct RacerParams {
    u8 pad0[0x8C];
    float unk8C;
};
typedef struct RacerParams RacerParams;

extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);

/* Publish racer->params and racer->body to globals; return
 * FloatRecipSafe(body->rearY * 13.962634f) scaled by
 * params->unk8C * racer->driveRatio. */
float func_8001A1DC(Racer *racer)
{
    RacerBody *linked = racer->body;
    float scaled = linked->rearY * 13.962634f;
    gCurRacerParams = racer->params;
    gCurRacerBody = linked;
    return FloatRecipSafe(scaled) * (gCurRacerParams->unk8C * racer->driveRatio);
}
