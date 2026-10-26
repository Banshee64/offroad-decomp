/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80102238;
extern float D_80080720[];

/* Read one sample from the second 1024-entry ring and advance its cursor. */
float func_80046888(void) {
    u32 index = D_80102238;
    float sample = D_80080720[index];
    D_80102238 = (index + 1) & 0x3FF;
    return sample;
}
