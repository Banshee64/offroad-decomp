/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);

/* Publish racer->params and racer->body to globals; return
 * FloatRecipSafe(body->rearY * 13.962634f) wheelTerm by
 * params->gearRatio[3] * racer->driveRatio. */
float RacerRpmPerSpeed(Racer *racer)
{
    RacerBody *body = racer->body;
    float wheelTerm = body->rearY * 13.962634f;
    gCurRacerParams = racer->params;
    gCurRacerBody = body;
    return FloatRecipSafe(wheelTerm) * (gCurRacerParams->gearRatio[3] * racer->driveRatio);
}
