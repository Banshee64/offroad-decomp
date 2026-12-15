/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_os.h"
extern s32 gPausePlayer;
extern s32 gPauseSelection;
/* gPausePlayer is 1-based: retail indexes from the word before
 * gPadInputPressed (0x800903B8, also gRearAxleBaseLoad's address). */
#define PAUSE_PAD_PRESSED ((volatile u32 *)gPadInputPressed - 1)
extern void GameStateInit(void), GfxBeginFrame(s32), GfxEndList(void);
extern void TaskInit(void);
extern void GameModeStartTask(void), SeqRequestResumeAll(s32);

/* Pause menu input for gPausePlayer (1-based, so
 * PAUSE_PAD_PRESSED[gPausePlayer] is that player's gPadInputPressed word):
 * button 4 or 0x20 confirms (Continue resumes the sequences, Quit asks, No
 * goes back, Yes resets to the front end); pad bits 0x02000000 /
 * 0x04000000 move between the two choices. Returns gPausePlayer. */
s32 PauseMenuUpdate(void)
{
    s32 selection;
    s32 result = gPausePlayer;
    if (result >= 0) {
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 4) || (PAUSE_PAD_PRESSED[gPausePlayer] & 0x20)) {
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
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x02000000) && gPauseSelection == 0) {
            SoundPlay(0x42F);
            gPauseSelection = 1;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x04000000) && gPauseSelection == 1) {
            SoundPlay(0x42F);
            gPauseSelection = 0;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x02000000) && gPauseSelection == 2) {
            SoundPlay(0x42F);
            gPauseSelection = 3;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x04000000) && gPauseSelection == 3) {
            SoundPlay(0x42F);
            gPauseSelection = 2;
        }
        result = gPausePlayer;
    }
    return result;
}
