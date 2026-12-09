/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

/* Volatile here as in func_80032630/func_80035890; the volatile store is also
   why retail leaves the first jal delay slot empty (reorg treats a volatile
   reference as a resource conflict and stops its backward scan). */
extern volatile s32 D_800D530C;

/* Clear the slots and set the volumes from the settings. */
void SoundInit(void)
{
    float startVolume, musicVolume, effectsVolume;

    SoundClearSlots();
    startVolume = gMusicSetting * 250.0f / 10.0f;
    musicVolume = gMusicSetting * 255.0f / 10.0f;
    effectsVolume = gEffectsSetting * 255.0f / 10.0f;
    D_800D530C = 0;
    gRadioNameShown = 0;
    gMusicStartVolume = startVolume;
    gMusicVolume = musicVolume;
    gEffectsVolume = effectsVolume;
    SeqSetEffectVolume(127);
    SeqSetMusicVolume(127);
}
