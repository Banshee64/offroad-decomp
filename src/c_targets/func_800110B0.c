/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern int gGameMode, gNumPlayers;
extern u32 gRaceInputActive;
extern volatile u32 gPadInputPressed[];
extern void CameraPickMode0Task(void), CameraPickMode1Task(void), CameraPickMode2Task(void);
extern PlayerTask *TaskCreateRaw(OffroadSchedulerCallback, u32);
extern OffroadSchedulerItem *TaskCreate(OffroadSchedulerCallback, u32);

/* Debug: per-controller buttons spawn the camera/replay helper threads.
   The pad loop stays a goto: as a do/while it gets loop notes and loop.c
   hoists the 0x400000/0x20000 masks into saved registers (retail keeps them
   as immediates). */
void PadRaceViewRadioButtons(void) {
    int i;
    u32 first, second;
    u32 pad[2]; /* unused local: retail frame has 8 spare bytes */
    volatile u32 *flags;
    PlayerTask *item;

    if (gGameMode != 3) return;
    if (!(gRaceInputActive & 1)) return;
    i = 0;
    if (gNumPlayers <= 0) return;
    first = 0x00100000;
    second = 0x00200000;
    flags = gPadInputPressed;
loop:
    if (*flags & first) {
        item = TaskCreateRaw(CameraPickMode0Task, 2);
        item->player = i;
    } else if (*flags & second) {
        item = TaskCreateRaw(CameraPickMode1Task, 2);
        item->player = i;
    } else if (*flags & 0x00400000) {
        item = TaskCreateRaw(CameraPickMode2Task, 2);
        item->player = i;
    }
    if ((*flags & 0x00020000) && gNumPlayers < 2) TaskCreate(RadioOpenTask, 2);
    i++;
    flags++;
    if (i < gNumPlayers) goto loop;
}

void func_800111E4(void) {
}
