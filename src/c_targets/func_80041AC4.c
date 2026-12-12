/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 gPausePlayer, gGameMode;
extern s32 gPauseSelection;
extern volatile u32 gRearAxleBaseLoad[]; /* gPadInputPressed - 1 (one word before it): gPausePlayer is 1-based */
extern void (*gFrameFuncDefault)(void);
extern void (*gFrameFunc)(void);
extern void GfxFullScreenQuad(void);
extern void GameStateInit(void), GfxBeginFrame(s32), GfxEndList(void);
extern s32 GfxWaitIdle(s32);
extern void TaskInit(void), TaskCreate(void (*)(void), u32);
extern void GameModeStartTask(void), func_80053DA4(s32);

s32 PauseMenuUpdate(void)
{
    s32 selection;
    s32 result = gPausePlayer;
    if (result >= 0) {
        if ((gRearAxleBaseLoad[gPausePlayer] & 4) || (gRearAxleBaseLoad[gPausePlayer] & 0x20)) {
            selection = gPauseSelection;
            if (selection == 1) {
                gPauseSelection = 2;
                SoundPlay(0x43B);
            } else if (selection == 2) {
                gPauseSelection = 0;
                SoundPlay(0x43B);
            } else if (selection == 3) {
                SoundStopAll();
                GfxFullScreenQuad();
                GameStateInit();
                GfxBeginFrame(0);
                GfxWaitIdle(0);
                GfxEndList();
                GfxBeginFrame(0);
                GfxWaitIdle(0);
                GfxEndList();
                TaskInit();
                TaskCreate(GameModeStartTask, 0xD000);
                gGameMode = 2;
                gPausePlayer = 0;
                gFrameFunc = gFrameFuncDefault;
            } else {
                func_80053DA4(1);
                gPausePlayer = 0;
            }
        }
        if ((gRearAxleBaseLoad[gPausePlayer] & 0x02000000) && gPauseSelection == 0) {
            SoundPlay(0x42F);
            gPauseSelection = 1;
        }
        if ((gRearAxleBaseLoad[gPausePlayer] & 0x04000000) && gPauseSelection == 1) {
            SoundPlay(0x42F);
            gPauseSelection = 0;
        }
        if ((gRearAxleBaseLoad[gPausePlayer] & 0x02000000) && gPauseSelection == 2) {
            SoundPlay(0x42F);
            gPauseSelection = 3;
        }
        if ((gRearAxleBaseLoad[gPausePlayer] & 0x04000000) && gPauseSelection == 3) {
            SoundPlay(0x42F);
            gPauseSelection = 2;
        }
        result = gPausePlayer;
    }
    return result;
}
