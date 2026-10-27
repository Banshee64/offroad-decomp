/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C, D_8007F95C;
extern u32 *D_80082784;
extern void func_80004278(u32 *), func_800284F0(u32 *);

/* Unlink matching objects onto the free list at D_8007F834; flagged ones only
 * have pointer fields 2 and 4 turned back into ids and stay linked. */
void func_8004C954(u32 *current, u32 id, u32 mask)
{
    u32 *previous;
    u32 *retired;
    u32 flags;
    u32 link;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[1];
check:
        if (!current) {
            return;
        }
        retired = current;
        if ((retired[6] & mask) != id) {
            continue;
        }
        flags = retired[5];
        if (flags & D_8007F964) {
            retired[5] = flags & ~D_8007F95C;
            if (retired[2] & 0x80000000) {
                retired[2] = ((u32 *)(unsigned long)retired[2])[6] >> 16;
            }
            if (retired[4] & 0x80000000) {
                retired[4] = ((u32 *)(unsigned long)retired[4])[6] >> 16;
            }
            continue;
        }
        if (flags & 0x1000) {
            D_80082784[((s32)retired[6] >> 16) & 0xFF]--;
        }
        if (retired[5] & D_8007F970) {
            func_80004278(retired);
        }
        if (retired[5] & D_8007F96C) {
            func_800284F0(retired);
        }
        current[5] &= ~D_8007F95C;
        current = (u32 *)(unsigned long)current[1];
        link = D_8007F834;
        D_8007F834 = (u32)(unsigned long)retired;
        previous[1] = (u32)(unsigned long)current;
        retired[0] = link;
        goto check;
    }
}
