#include "offroad_scheduler_matching.h"
typedef struct SortNode {
    struct SortNode *next;
    u32 words1_2[2];
    struct SortNode *backup;
    u32 words4_9[6];
    s32 keys[3];
} SortNode;
extern SortNode *D_8012C270;

void func_80045124(s32 axis)
{
    /* The retail routine dereferences the head before checking it: nonempty list required. */
#ifdef OFFROAD_HOST_TEST
#define REG(type, name, reg) type name
#else
#define REG(type, name, reg) register type name __asm__(reg)
#endif
    /* Zero-instruction constraints retain the retail list-walk register allocation. */
    REG(SortNode **, previous, "$6");
    REG(SortNode *, current, "$7");
    REG(SortNode *, next, "$5");
    REG(SortNode *, following, "$3");
    REG(SortNode *, first, "$2");
    REG(s32, swap, "$2");
    s32 changed, a, b;
restart:
    previous = &D_8012C270;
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
            swap = a < b;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(swap) : "0"(swap));
#endif
            if (swap) {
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
        previous = (SortNode **)D_8012C270;
        do {
            following = ((SortNode *)previous)->next;
            ((SortNode *)previous)->backup = following;
            previous = (SortNode **)following;
        } while (following);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
