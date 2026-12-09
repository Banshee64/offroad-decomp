/* kmc-flags: -g */
#include "offroad_sound.h"

/* Play an effect at full volume and priority in any effect slot. */
s32 SoundPlay(u32 id)
{
    return SoundStartInSlots(id, 255, 1.0f, gEffectSlots);
}
