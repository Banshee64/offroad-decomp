/* kmc-flags: -g */
#include "offroad_sound.h"

/* No callers found. */
void SoundApplyEffectsSetting(void)
{
    gEffectsVolume = (s32)((float)gEffectsSetting * 255.0f / 10.0f);
}
