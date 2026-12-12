/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);
float RacerDriveRatioAddTopSpeed(Racer *racer,float input)
{
    RacerBody *owner=racer->body;
    RacerParams *physics=racer->params;
    float base=owner->rearY*13.962634086608887f;
    float value=input*physics->gearRatio[3]*racer->driveRatio;
    float result;
    gCurRacerParams=physics;
    gCurRacerBody=owner;
    result=FloatRecipSafe(value+base);
    return racer->driveRatio*base*result;
}
