#include "offroad_scheduler_matching.h"
typedef struct SortNode {
    struct SortNode *next;
    u32 words1_2[2];
    struct SortNode *backup;
    u32 words4_9[6];
    s32 keys[3];
} SortNode;
extern SortNode *D_8012C270, **D_8007F848;
extern u32 D_8007F830, D_8009599C, D_8015E5B4;
extern SortNode D_80095988, D_801067B8, D_800970B0;
extern void func_80045344(SortNode *, SortNode *, SortNode *, s32);
extern void func_80045650(s32), func_800453FC(s32), func_800453D0(s32);
extern void func_80045454(s32), func_80045428(s32), func_80045480(s32);

void func_800451D0(s32 axis)
{
    /* Both the selected head and the backup-link list must be nonempty. */
#ifdef OFFROAD_HOST_TEST
#define REG(type, name, reg) type name
#else
#define REG(type, name, reg) register type name __asm__(reg)
#endif
    REG(SortNode **, previous, "$6");
    REG(SortNode *, current, "$17");
    REG(SortNode *, next, "$16");
    REG(SortNode *, following, "$4");
    REG(SortNode *, first, "$2");
    REG(u32, flag, "$4");
    s32 changed, a, b;
    SortNode *list;
    D_8007F830 = 1;
restart:
    previous = D_8007F848;
    following = *previous;
    current = following;
    first = following;
    following = following->next;
    changed = 0;
    next = following;
    if (first) {
        if (following) {
again:
            a = current->keys[axis];
            b = next->keys[axis];
            if (!D_8007F830) goto sorted;
            if (a < b) {
                *previous = next;
                following = next->next;
                changed = 1;
                previous = &next->next;
                next->next = current;
                next = following;
                current->next = following;
                if (following) goto again;
                goto restart;
            } else {
                previous = &current->next;
                following = next->next;
                current = next;
                next = following;
            }
            if (following) goto again;
            if (changed) goto restart;
        }
sorted:
        previous = (SortNode **)D_8012C270;
        do {
            following = ((SortNode *)previous)->next;
            ((SortNode *)previous)->backup = following;
            previous = (SortNode **)following;
        } while (following);
        flag = D_8009599C;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(flag) : "0"(flag));
#endif
        list = flag ? &D_801067B8 : &D_80095988;
        func_80045344(next, current, list, axis);
        func_80045344(next, current, &D_800970B0, axis);
        flag = D_8015E5B4;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(flag) : "0"(flag));
#endif
        if (!flag) {
            func_80045650(axis);
            func_800453FC(axis);
            func_800453D0(axis);
            func_80045454(axis);
            func_80045428(axis);
            func_80045480(axis);
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
