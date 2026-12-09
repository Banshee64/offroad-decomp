/* kmc-flags: -g */
#include "offroad_sound.h"

extern u32 *D_80106000; /* current scheduler context */
extern OffroadSchedulerItem *func_8004424C(void *entry);
extern void func_80043FF0(void);     /* end this task */
extern void func_80043FBC(s32, s32); /* wait */
extern void func_80048408(s32, s32); /* empty */

/* Handle the volume buttons until 60 frames pass without a change. Ends at
   once if the task is already running. */
void MasterVolumeTask(void)
{
    D_80106000[2] = (u32)MasterVolumeTask;
    if (func_8004424C(MasterVolumeTask) != 0) {
        func_80043FF0();
    }
    for (;;) {
        if (gMasterVolumeTimer >= 60) {
            func_80043FF0();
        }
        func_80043FBC(0, 1);
        MasterVolumeInput();
        func_80048408(47, gMasterVolume);
    }
}
