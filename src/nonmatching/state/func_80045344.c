#include "offroad_scheduler_matching.h"
typedef struct SortNode {
    u32 first;
    struct SortNode *next;
    u32 words2_4[3];
    u32 flags;
    u32 words6_9[4];
    s32 keys[3];
} SortNode;
extern u32 D_8007F95C;

void func_80045344(u32 unused0, u32 unused1, SortNode *previous, s32 axis)
{
#ifdef OFFROAD_HOST_TEST
#define REG(type, name, reg) type name
#else
#define REG(type, name, reg) register type name __asm__(reg)
#endif
    REG(SortNode *, current, "$8");
    REG(SortNode *, next, "$5");
    REG(SortNode *, following, "$4");
    REG(u32, flags, "$4");
    REG(u32, mask, "$2");
    s32 a, b;
    (void)unused0;
    (void)unused1;
    following = previous->next;
    if (following) {
        next = following->next;
        current = following;
        if (next) {
again:
                a = current->keys[axis];
                b = next->keys[axis];
                flags = current->flags;
                if (b >= a) goto advance;
                mask = flags & D_8007F95C;
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile("" : "=r"(mask) : "0"(mask));
#endif
                if (mask) {
                    previous->next = next;
                    following = next->next;
                    previous = next;
                    next->next = current;
                    next = following;
                    current->next = following;
                } else {
advance:
                    following = next->next;
                    previous = current;
                    current = next;
                    next = following;
                }
            if (following) goto again;
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
