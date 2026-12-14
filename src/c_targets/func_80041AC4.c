/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"
extern s32 gPausePlayer, gGameMode;
extern s32 gPauseSelection;
extern volatile u32 gRearAxleBaseLoad[]; /* gPadInputPressed - 1 (one word before it): gPausePlayer is 1-based */
extern void (*gFrameFuncDefault)(void);
extern void (*gFrameFunc)(void);
extern void GfxFullScreenQuad(void);
extern void GameStateInit(void), GfxBeginFrame(s32), GfxEndList(void);
extern s32 GfxWaitIdle(s32);
extern void TaskInit(void), TaskCreate(void (*)(void), u32);
extern void GameModeStartTask(void), SeqRequestResumeAll(s32);

/* Pause menu input for gPausePlayer (1-based, so
 * gRearAxleBaseLoad[gPausePlayer] is that player's gPadInputPressed word):
 * button 4 or 0x20 confirms (Continue resumes the sequences, Quit asks, No
 * goes back, Yes resets to the front end); pad bits 0x02000000 /
 * 0x04000000 move between the two choices. Returns gPausePlayer. */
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
                SeqRequestResumeAll(1);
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
