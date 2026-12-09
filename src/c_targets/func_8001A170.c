/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x7C];
    float unk7C;
} Body; /* racer body scene object */

typedef struct {
    u8 pad0[0x8C];
    float unk8C;
} RacerParams;

typedef struct {
    u8 pad0[0x10];
    Body *body;
    u8 pad14[0x6C - 0x14];
    RacerParams *params;
    u8 pad70[0x2D4 - 0x70];
    float unk2D4;
    u8 pad2D8[0x2F4 - 0x2D8];
} Racer; /* 0x2F4 bytes */

extern RacerParams *gCurRacerParams;
extern Body *gCurRacerBody;
extern float FloatRecipSafe(float);

float func_8001A170(Racer *racer)
{
    RacerParams *a = racer->params;
    Body *b = racer->body;
    float input = a->unk8C * racer->unk2D4;
    float scale = b->unk7C * 13.962634f;

    gCurRacerParams = a;
    gCurRacerBody = b;
    return scale * FloatRecipSafe(input);
}
