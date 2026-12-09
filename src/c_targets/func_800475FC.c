/* kmc-flags: -g */
#include "offroad_sound.h"

extern s32 gNumPlayers; /* number of players */

/* Play an effect in one of the player's slots, or in any effect slot in a
   one-player game. */
s32 SoundPlayScaledForPlayer(u32 id, u8 volume, float priorityScale, s32 player)
{
    s16 *slots;

    if (gNumPlayers == 1) {
        slots = gEffectSlots;
    } else {
        slots = gPlayer1Slots;
        if (player == 1) {
            slots = gPlayer2Slots;
        }
    }
    return SoundStartInSlots(id, volume, priorityScale, slots);
}
