/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern void ObjBounceRun(s32 mode);

/* Bounce task entry: ObjBounceRun mode 1 (keeps 0.75 of the speed, no settling). */
void ObjBounce75Task(void)
{
    ObjBounceRun(1);
}
