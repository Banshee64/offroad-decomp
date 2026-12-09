/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x3C];
    float x;
    float eyeY;
    float z;
} Record80094A70; /* 72 bytes */

extern s32 gNumPlayers;
extern u32 gWindowForwardPrev[];
extern u32 gWindowForward[];
extern u32 gPlayerSection[];
typedef struct { float *p; } PtrSlot;
extern PtrSlot gCameraTargets[];
extern Record80094A70 gCameras[];
extern u32 gStepSection;
extern s32 TrackSectionStep(u32, s32, s32);
extern void TrackMarkWindow(u32, s32, u32);
extern void TrackUnloadSections(void);
extern void TaskWait(s32, s32);
extern void TrackLoadSections(void);

/* Task loop: each frame, for every player whose gWindowForward entry is
   unchanged, check its gPlayerSection entry against the player's x/z
   (gCameraTargets object, else the gCameras record) with TrackSectionStep and
   reset it to gStepSection when that reports a change. When anything changed
   (including gWindowForward entries), refresh all players through
   TrackMarkWindow, then TrackUnloadSections, wait a frame and TrackLoadSections.
   Each position source makes its own TrackSectionStep call; jump2
   cross-jumps the two calls into one. */
void TrackStreamTask(void)
{
    s32 changed;
    s32 i;

    while (1) {
        changed = 0;
        for (i = 0; i < gNumPlayers; i++) {
            if (gWindowForwardPrev[i] != gWindowForward[i]) {
                changed++;
            } else {
                if (gCameraTargets[i].p != 0) {
                    if (TrackSectionStep(gPlayerSection[i], (s32)gCameraTargets[i].p[12], (s32)gCameraTargets[i].p[14])) {
                        changed++;
                        gPlayerSection[i] = gStepSection;
                    }
                } else if (TrackSectionStep(gPlayerSection[i], (s32)gCameras[i].x, (s32)gCameras[i].z)) {
                    changed++;
                    gPlayerSection[i] = gStepSection;
                }
            }
            gWindowForwardPrev[i] = gWindowForward[i];
        }
        if (changed > 0) {
            for (i = 0; i < gNumPlayers; i++) {
                TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
            }
            TrackUnloadSections();
            TaskWait(0, 1);
            TrackLoadSections();
        }
        TaskWait(0, 1);
    }
}
