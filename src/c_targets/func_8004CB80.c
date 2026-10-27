/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_8007F84C;
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C;
extern void func_80004278(u32 *), func_800284F0(u32 *), func_8004CC7C(u32 *);

/* Release every matching object on the second list unless it is pinned. */
void func_8004CB80(u32 id, u32 mask)
{
    u32 *current = D_8007F84C;
    u32 *previous;
    u32 *retired;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[0];
        for (;;) {
            u32 flags;
            u32 old_free;

            if (!current) {
                return;
            }
            retired = current;
            if ((retired[6] & mask) != id) {
                break;
            }
            flags = retired[5];
            if (flags & D_8007F964) {
                break;
            }
            if (flags & D_8007F970) func_80004278(retired);
            if (retired[5] & D_8007F96C) func_800284F0(retired);
            if (retired[5] & 0x300) func_8004CC7C(retired);
            current = (u32 *)(unsigned long)current[0];
            old_free = D_8007F834;
            D_8007F834 = (u32)(unsigned long)retired;
            previous[0] = (u32)(unsigned long)current;
            retired[0] = old_free;
        }
    }
}
