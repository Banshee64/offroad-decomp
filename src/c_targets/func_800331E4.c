/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern s32 gRaceEndReady;
extern void GameModeStartTask(void);

/* Attract-demo race end: once the race end is ready, pick the next game mode
 * (7 unless attract mode 2; demo segment wraps after 3), stop sound, draw
 * a full-screen quad, kill the race task classes, advance gDemoRacer (0..3), restore
 * the frame function and start GameModeStartTask. Ends itself. */
void DemoRaceEnd(void)
{
    if (gRaceEndReady == 0) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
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
    TaskSetNext(TASK_CTX(u32)[1], -1);
}
