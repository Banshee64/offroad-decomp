#include "offroad_scheduler_matching.h"

extern void **D_8007F834;
extern s32 D_8007FDE8;
extern s32 func_800458DC(void **node);

/* Retain the lowest observed count for the shared linked-list head. */
void func_800458F8(void)
{
    s32 count = func_800458DC(D_8007F834);

    if (count < D_8007FDE8) {
        D_8007FDE8 = count;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
