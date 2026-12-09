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

/* Publish racer->params and racer->body to globals; return
 * FloatRecipSafe(body->unk7C * 13.962634f) scaled by
 * params->unk8C * racer->unk2D4. */
float func_8001A1DC(Racer *racer)
{
    Body *linked = racer->body;
    float scaled = linked->unk7C * 13.962634f;
    gCurRacerParams = racer->params;
    gCurRacerBody = linked;
    return FloatRecipSafe(scaled) * (gCurRacerParams->unk8C * racer->unk2D4);
}
