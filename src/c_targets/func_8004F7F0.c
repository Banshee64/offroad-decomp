/* kmc-flags: -g */
#include "offroad_types.h"
extern void *volatile gAudioTaskActive;
extern s16 gAudioTaskRunning;
extern volatile u16 gGfxYielded;
extern volatile s32 gGfxListRunning;
extern u32 D_80105EBC[];
extern u8 gGfxTask[];
extern s32 func_8005DAE0(void *);
extern void RspStartTask(void *), VideoKick(void);

void VideoOnSpDone(void)
{
    if (gAudioTaskActive) {
        if (gAudioTaskRunning) {
            gAudioTaskActive = 0;
            VideoKick();
            return;
        }
        if (!func_8005DAE0(gGfxTask)) {
            gGfxYielded = 0;
            *(u32 *)((u8 *)D_80105EBC + gGfxListRunning * 20) = 1;
            gGfxListRunning = -1;
        }
        RspStartTask(gAudioTaskActive);
        gAudioTaskRunning = 1;
        return;
    }
    *(u32 *)((u8 *)D_80105EBC + gGfxListRunning * 20) = 1;
    gGfxListRunning = -1;
    VideoKick();
}
