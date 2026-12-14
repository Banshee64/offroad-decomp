/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern s32 gNumPlayers; /* number of players */
extern s32 gTextFlags; /* text flags; 4 centres the text */
extern s32 gFrameTicks; /* frames since the last update */
extern u32 gLinkHeaderFlags;
extern void TaskExit(void);       /* end this task */
extern void TaskSetNext(void *, s32); /* continue at a function */
extern void TaskWait(s32, s32);   /* wait */
extern void TextSetFont(s32);        /* select a font */
extern void TextDraw(s32, s32, char *); /* draw text */

/* Stop every sequence and clear the sound slots. */
void SoundStopAll(void)
{
    SeqStopAll();
    SoundClearSlots();
}

/* Stop the music, then change track. */
void RadioOpenTask(void)
{
    gLinkHeaderFlags |= 0x400;
    SeqStopTag(SOUND_SLOT_TAG(SOUND_MUSIC_SLOT));
    TaskSetNext(RadioNextTask, 1);
}

/* Play the next radio choice and show its name for 60 frames. One-player
   games only. */
void RadioNextTask(void)
{
    s32 elapsed;

    if (gNumPlayers == 2) TaskExit();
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
            TaskWait(0, 1);
            TextSetFont(1);
            gTextFlags |= 4;
            TextDraw(256, 349, gRadioNames[gRadioTrack]);
            /* Retail discards the other bits here; this is not an AND-not. */
            gTextFlags = (~gTextFlags) & 4;
            TextSetFont(0);
            elapsed = (s32)((u32)elapsed + (u32)gFrameTicks);
        }
        if (elapsed < 60) goto again;
        gRadioNameShown = 0;
    }
    TaskExit();
}
