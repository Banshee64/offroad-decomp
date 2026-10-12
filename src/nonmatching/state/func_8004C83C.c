#include "offroad_scheduler_matching.h"
extern u32 *D_8007F848;
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C, D_8007F95C;
extern void func_80004278(u32 *), func_800284F0(u32 *), func_8004CC7C(u32 *);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

void func_8004C83C(u32 id, u32 mask)
{
    LOCAL(u32 *, current, "$16") = D_8007F848;
    LOCAL(u32 *, retired, "$17");
    LOCAL(u32 *, previous, "$18");
    u32 flags, clear_mask, old_free;
advance:
    previous = current;
next:
    current = (u32 *)(unsigned long)current[0];
    if (!current) goto done;
visit:
    retired = current;
    if ((current[6] & mask) != id) goto advance;
    flags = current[5];
    if (flags & D_8007F964) {
        previous = current;
        goto next;
    }
    if (flags & D_8007F970) func_80004278(current);
    if (current[5] & D_8007F96C) func_800284F0(current);
    if (current[5] & 0x300) func_8004CC7C(current);
    clear_mask = D_8007F95C;
    flags = current[5];
    flags &= ~clear_mask;
    current[5] = flags;
    current = (u32 *)(unsigned long)current[0];
    old_free = D_8007F834;
    D_8007F834 = (u32)(unsigned long)retired;
    previous[3] = (u32)(unsigned long)current;
    previous[0] = (u32)(unsigned long)current;
    retired[0] = old_free;
    if (current) goto visit;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
