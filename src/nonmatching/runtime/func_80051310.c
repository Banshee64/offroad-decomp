#include "offroad_types.h"
extern u32 D_80084A90, D_80084A94;

void func_80051310(u32 callback, u32 argument)
{
    D_80084A90 = callback;
    D_80084A94 = argument;
}
