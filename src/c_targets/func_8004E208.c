/* kmc-flags: -g */
/* 0 when func_8004D75C returns 0, otherwise 1. The case order (1, 0,
   default) decides the branch layout: retail keeps the beq for case 1 and a
   separate jump for default, which only survive when case 1 comes first. */
#include "offroad_types.h"
extern s32 func_8004D75C(void);

s32 func_8004E208(void)
{
    s32 result;

    switch (func_8004D75C()) {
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
