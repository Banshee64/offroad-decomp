/* kmc-flags: -g */
/* 0 when PadHasNoPak returns 0, otherwise 1. The case order (1, 0,
   default) decides the branch layout: retail keeps the beq for case 1 and a
   separate jump for default, which only survive when case 1 comes first. */
#include "offroad_types.h"
extern s32 PadHasNoPak(void);

s32 PakCheckNoPak(void)
{
    s32 result;

    switch (PadHasNoPak()) {
    case 1:
        result = 1;
        break;
    case 0:
        result = 0;
        break;
    default:
        result = 1;
        break;
    }
    return result;
}
