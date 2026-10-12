/* Parked non-matching draft (2026-10-12): asm_diff penalty 445.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006D068;
extern void func_80019C08(void);

void func_80007AB8(u32 *object, s32 base)
{
    if (!(object[0] & 8)) {
        u32 flags = object[0];
        float v;

        object[6] = (u32)func_80019C08;
        object[0] = flags & ~0x40000000;
        if (flags & 2) {
            D_8006D068 &= ~0x40000000;
        }
        v = ((float *)object)[58];
        object[12] = base + 10;
        if (v > 0.0f) {
            object[12] = base + 25;
        } else if (v < -19.555555f) {
            object[12] = base - 5;
        }
    }
}
