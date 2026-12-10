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

float func_8001A170(Racer *racer)
{
    RacerParams *a = racer->params;
    RacerBody *b = racer->body;
    float input = a->unk8C * racer->driveRatio;
    float scale = b->rearY * 13.962634f;

    gCurRacerParams = a;
    gCurRacerBody = b;
    return scale * FloatRecipSafe(input);
}
