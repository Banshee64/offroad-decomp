/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);

/* Publish racer->params and racer->body to globals; return
 * FloatRecipSafe(body->rearY * 13.962634f) scaled by
 * params->gearRatio[3] * racer->driveRatio. */
float RacerRpmPerSpeed(Racer *racer)
{
    RacerBody *linked = racer->body;
    float scaled = linked->rearY * 13.962634f;
    gCurRacerParams = racer->params;
    gCurRacerBody = linked;
    return FloatRecipSafe(scaled) * (gCurRacerParams->gearRatio[3] * racer->driveRatio);
}
