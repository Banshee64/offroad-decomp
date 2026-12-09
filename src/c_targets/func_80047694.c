/* kmc-flags: -g */
#include "offroad_sound.h"

/* Play an effect at full volume and priority in one of the player's slots. */
s32 SoundPlayForPlayer(u32 id, s32 player)
{
    return SoundPlayScaledForPlayer(id, 255, 1.0f, player);
}
