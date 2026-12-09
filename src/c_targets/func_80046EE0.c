/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern volatile SoundSlot gSoundSlots[];
extern s32 gSoundReady;

/* Change the volume (0-255) of the sound playing in a slot, scaled by the
   music or effects volume. Reusing `volume` for the scaled value keeps
   the signed /2 that retail emits. */
void SoundSetVolume(s32 slot, s32 volume)
{
    SeqTrackParams params;

    if (gSoundSlots[slot].id != -1 && gSoundReady != 0) {
        if (slot == SOUND_MUSIC_SLOT) {
            volume = (u8)(u32)((float)gMusicVolume * (float)volume / 255.0f);
        } else {
            volume = (u8)(u32)((float)gEffectsVolume * (float)volume / 255.0f);
        }
        gSoundSlots[slot].volume = volume;
        params.flags = SEQ_PARAM_VOLUME;
        params.volume = volume / 2;
        SeqUpdateTag(SOUND_SLOT_TAG(slot), &params);
    }
}
