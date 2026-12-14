/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_sequencer.h"
extern s32 gGameMode, gScreenBlanked, gPausePlayer, gPauseSelection;
extern volatile u32 gPadInputPressed[2];
extern void RumbleStop(s32), SeqRequestPauseAll(s32, s32);

/* Pause check (race mode 3, screen shown): player 1's start button, or
 * either player's when allowSecond, stops the rumble, pauses the sequences
 * (SeqRequestPauseAll(1, 3)) and opens the pause menu for that player.
 * Returns gPausePlayer (0 if not paused). */
s32 PauseCheckStart(s32 allowSecond)
{
    s32 result;
    if (gGameMode != 3 || gScreenBlanked != 0) {
        result = 0;
    } else {
        if (allowSecond == 0) {
            if (gPadInputPressed[0] & 4) {
                RumbleStop(0);
                RumbleStop(1);
                SeqRequestPauseAll(1, 3);
                gPausePlayer = 1;
                gPauseSelection = 0;
            }
        } else if (gPadInputPressed[0] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            SeqRequestPauseAll(1, 3);
            gPausePlayer = 1;
            gPauseSelection = 0;
        } else if (gPadInputPressed[1] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            SeqRequestPauseAll(1, 3);
            gPausePlayer = 2;
            gPauseSelection = 0;
        }
        result = gPausePlayer;
    }
    return result;
}
