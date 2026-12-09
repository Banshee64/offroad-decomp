/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern s32 D_8006DA10; /* number of players */
extern s32 D_80100130; /* text flags; 4 centres the text */
extern s32 D_800969AC; /* frames since the last update */
extern u32 D_8012C33C;
extern void func_80043FF0(void);       /* end this task */
extern void func_80043EBC(void *, s32); /* continue at a function */
extern void func_80043FBC(s32, s32);   /* wait */
extern void func_8002FB10(s32);        /* select a font */
extern void func_8002FDD0(s32, s32, char *); /* draw text */

void SoundStopAll(void)
{
    SeqStopAll();
    SoundClearSlots();
}

/* Stop the music, then change track. */
void RadioOpenTask(void)
{
    D_8012C33C |= 0x400;
    SeqStopTag(SOUND_SLOT_TAG(SOUND_MUSIC_SLOT));
    func_80043EBC(RadioNextTask, 1);
}

/* Play the next radio choice and show its name for 60 frames. One-player
   games only. */
void RadioNextTask(void)
{
    s32 elapsed;

    if (D_8006DA10 == 2) func_80043FF0();
    if (gRadioNameShown) {
        gRadioNameShown = 1;
    } else {
        gRadioTrack = (s32)((u32)gRadioTrack + 1);
        if (gRadioTrack >= RADIO_NUM_CHOICES) gRadioTrack = 0;
        MusicPlay(gRadioSounds[gRadioTrack]);
        elapsed = 0;
        gRadioNameShown = 1;
    /* Explicit back edge avoids KMC's loop-invariant table-address hoist. */
    again:
        {
            func_80043FBC(0, 1);
            func_8002FB10(1);
            D_80100130 |= 4;
            func_8002FDD0(256, 349, gRadioNames[gRadioTrack]);
            /* Retail discards the other bits here; this is not an AND-not. */
            D_80100130 = (~D_80100130) & 4;
            func_8002FB10(0);
            elapsed = (s32)((u32)elapsed + (u32)D_800969AC);
        }
        if (elapsed < 60) goto again;
        gRadioNameShown = 0;
    }
    func_80043FF0();
}
