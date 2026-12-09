/* kmc-flags: -g */
#include "offroad_sound.h"

extern int gGameMode, gNumPlayers;
extern u32 gRaceInputActive;
extern volatile u32 gPadInputPressed[];
extern void CameraPickMode0Task(void), CameraPickMode1Task(void), CameraPickMode2Task(void);
extern OffroadSchedulerItem *TaskCreateRaw(OffroadSchedulerCallback, u32);
extern OffroadSchedulerItem *TaskCreate(OffroadSchedulerCallback, u32);

/* Debug: per-controller buttons spawn the camera/replay helper threads. */
void PadRaceViewRadioButtons(void) {
    int i;
    u32 first, second;
    u32 pad[2]; /* unused local: retail frame has 8 spare bytes */
    volatile u32 *flags;
    OffroadSchedulerCallback entry;
    OffroadSchedulerItem *item;

    if (gGameMode != 3) return;
    if (!(gRaceInputActive & 1)) return;
    i = 0;
    if (gNumPlayers <= 0) return;
    first = 0x00100000;
    second = 0x00200000;
    flags = gPadInputPressed;
loop:
    if (*flags & first) entry = CameraPickMode0Task;
    else if (*flags & second) entry = CameraPickMode1Task;
    else if (*flags & 0x00400000) entry = CameraPickMode2Task;
    else goto extra;
    item = TaskCreateRaw(entry, 2);
    item->unk14 = i;
extra:
    if ((*flags & 0x00020000) && gNumPlayers < 2) TaskCreate(RadioOpenTask, 2);
    i++;
    flags++;
    if (i < gNumPlayers) goto loop;
}

void func_800111E4(void) {
}
