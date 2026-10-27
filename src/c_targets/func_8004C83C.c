/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_8007F848;
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C, D_8007F95C;
extern void func_80004278(u32 *), func_800284F0(u32 *), func_8004CC7C(u32 *);

/* Release every listed object whose masked id matches, unless it is pinned. */
void func_8004C83C(u32 id, u32 mask)
{
    u32 *current = D_8007F848;
    u32 *previous;
    u32 *retired;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[0];
        if (!current) {
            return;
        }
        for (;;) {
            u32 flags;
            u32 old_free;

            retired = current;
            if ((current[6] & mask) != id) {
                break;
            }
            flags = current[5];
            if (flags & D_8007F964) {
                break;
            }
            if (flags & D_8007F970) func_80004278(current);
            if (current[5] & D_8007F96C) func_800284F0(current);
            if (current[5] & 0x300) func_8004CC7C(current);
            current[5] &= ~D_8007F95C;
            current = (u32 *)(unsigned long)current[0];
            old_free = D_8007F834;
            D_8007F834 = (u32)(unsigned long)retired;
            previous[3] = (u32)(unsigned long)current;
            previous[0] = (u32)(unsigned long)current;
            retired[0] = old_free;
            if (!current) {
                return;
            }
        }
    }
}
