/* kmc-flags: -g */
#include "offroad_types.h"

extern void ObjBounceRun(s32 mode);

/* Bounce task entry: ObjBounceRun mode 0 (keeps half the speed, then settles). */
void ObjBounce50Task(void)
{
    ObjBounceRun(0);
}
