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
float func_8001A0E0(Racer *racer,float input)
{
    RacerBody *owner=racer->body;
    RacerParams *physics=racer->params;
    float base=owner->rearY*13.962634086608887f;
    float value=input*physics->unk8C*racer->driveRatio;
    float result;
    gCurRacerParams=physics;
    gCurRacerBody=owner;
    result=FloatRecipSafe(value+base);
    return racer->driveRatio*base*result;
}
