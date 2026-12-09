/* kmc-flags: -g */
#include "offroad_sound.h"

/* Start an effect in its definition's slot, if effects are on. */
s32 SoundPlayInOwnSlot(u32 id)
{
    if (gEffectsEnabled != 0) {
        return SoundStart(id, gEffectsVolume);
    }
    return 0;
}
