/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80101D6C;
extern float D_80080720[];

/* Read one sample from the 1024-entry ring and advance its cursor. */
float func_80046738(void) {
    u32 index = D_80101D6C;
    float sample = D_80080720[index];

    D_80101D6C = (index + 1) & 0x3FF;
    return sample;
}
