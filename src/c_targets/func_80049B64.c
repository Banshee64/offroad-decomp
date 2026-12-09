/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern void ObjBounceRun(s32 mode);

void ObjBounce75Task(void)
{
    ObjBounceRun(1);
}
