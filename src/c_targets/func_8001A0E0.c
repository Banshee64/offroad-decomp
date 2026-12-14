/* kmc-flags: -g */
#include "offroad_scene.h"


extern RacerParams *gCurRacerParams;
extern RacerBody *gCurRacerBody;
extern float FloatRecipSafe(float);
/* Return the racer's driveRatio scaled so that its top speed (as in RacerTopSpeed:
   rearY * 13.96 / (top gear ratio * driveRatio)) rises by speedGain; caches the
   params and body in gCurRacerParams/gCurRacerBody. */
float RacerDriveRatioAddTopSpeed(Racer *racer,float speedGain)
{
    RacerBody *body=racer->body;
    RacerParams *params=racer->params;
    float base=body->rearY*13.962634086608887f;
    float gearTerm=speedGain*params->gearRatio[3]*racer->driveRatio;
    float result;
    gCurRacerParams=params;
    gCurRacerBody=body;
    result=FloatRecipSafe(gearTerm+base);
    return racer->driveRatio*base*result;
}
