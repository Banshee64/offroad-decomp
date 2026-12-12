/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);

float RacerTopSpeed(Racer *racer)
{
    RacerParams *a = racer->params;
    RacerBody *b = racer->body;
    float input = a->gearRatio[3] * racer->driveRatio;
    float scale = b->rearY * 13.962634f;

    gCurRacerParams = a;
    gCurRacerBody = b;
    return scale * FloatRecipSafe(input);
}
