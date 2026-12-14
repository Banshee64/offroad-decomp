/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);

/* Top speed in top gear: rearY * 13.96 / (gearRatio[3] * driveRatio); caches the
   params and body in gCurRacerParams/gCurRacerBody. */
float RacerTopSpeed(Racer *racer)
{
    RacerParams *params = racer->params;
    RacerBody *body = racer->body;
    float gearTerm = params->gearRatio[3] * racer->driveRatio;
    float scale = body->rearY * 13.962634f;

    gCurRacerParams = params;
    gCurRacerBody = body;
    return scale * FloatRecipSafe(gearTerm);
}
