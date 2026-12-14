/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceEndReady;
extern s32 gGameMode;
extern s32 gDemoSegment;
extern s32 gDemoRacer;
extern s32 gFrameFunc;
extern s32 gFrameFuncDefault;
extern void GfxFullScreenQuad(void);
extern void TaskKillClass(s32, s32);
extern void GameModeStartTask(void);
extern void TaskCreate(void (*callback)(void), u32 mask);
extern void TaskSetNext(u32 callback, s32 delay);

/* Attract-demo race end: once the race end is ready, pick the next game mode
 * (7 unless attract mode 2; demo segment wraps after 3), stop sound, draw
 * a full-screen quad, kill the race task classes, advance gDemoRacer (0..3), restore
 * the frame function and start GameModeStartTask. Ends itself. */
void DemoRaceEnd(void)
{
    if (gRaceEndReady == 0) {
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    if (gGameMode != 2) {
        if (gDemoSegment >= 3) {
            gDemoSegment = 0;
        }
        gGameMode = 7;
    }
    SoundStopAll();
    GfxFullScreenQuad();
    TaskKillClass(0x800, 0x800);
    TaskKillClass(0xA00, 0xA00);
    if (++gDemoRacer >= 4) {
        gDemoRacer = 0;
    }
    gFrameFunc = gFrameFuncDefault;
    TaskCreate(GameModeStartTask, 0xC000);
    TaskSetNext(gCurrentTask[1], -1);
}
