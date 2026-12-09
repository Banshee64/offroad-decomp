/* kmc-flags: -g */
#include "offroad_sound.h"

/* Update the volumes after a change of the settings. No callers found. */
void SoundApplySettings(void)
{
    s32 startVolume;
    s32 musicVolume;

    startVolume = (s32)((float)gMusicSetting * 250.0f / 10.0f);
    gEffectsVolume = (s32)((float)gEffectsSetting * 255.0f / 10.0f);
    musicVolume = (s32)((float)gMusicSetting * 255.0f / 10.0f);
    gMusicStartVolume = startVolume;
    gMusicVolume = musicVolume;
    if (musicVolume != 0) {
        SoundSetVolume(SOUND_MUSIC_SLOT, startVolume);
    } else {
        SoundStopSlot(SOUND_MUSIC_SLOT);
    }
}
