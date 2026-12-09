/* kmc-flags: -g */
#include "offroad_sound.h"

/* Play an effect in any effect slot. */
s32 SoundPlayScaled(u32 id, u8 volume, float priorityScale)
{
    return SoundStartInSlots(id, volume, priorityScale, gEffectSlots);
}
