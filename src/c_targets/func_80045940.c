#include "offroad_scheduler_matching.h"

extern s32 D_80100128;
extern s32 D_800959AC;
extern s32 D_800963CC;
extern s32 D_8010224C;

/* Reset the four process-wide runtime flags for this subsystem. */
void func_80045940(void)
{
    D_80100128 = 0;
    D_800959AC = 0;
    D_800963CC = 0;
    D_8010224C = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
