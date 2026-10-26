/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct { u8 bytes[756]; } Racer;
extern s32 D_8006DA10, D_800D5310[];
extern Racer D_80103BF0[];

/* Return the slot whose racer record is `model` (0 if none). */
s32 func_8003142C(Racer *model)
{
    s32 i;
    for (i = 0; i < D_8006DA10; i++) {
        if (model == &D_80103BF0[D_800D5310[i]]) return i;
    }
    return 0;
}
