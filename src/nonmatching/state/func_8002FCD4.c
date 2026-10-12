#include "offroad_types.h"
extern u8 D_801A9DC0[];

void func_8002FCD4(s32 value, u8 *output)
{
    output += 10;
    *output = 0;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15]; value >>= 4;
    *--output = D_801A9DC0[value & 15];
    *--output = 'X';
    *--output = '0';
}
