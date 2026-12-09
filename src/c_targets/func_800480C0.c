/* kmc-flags: -g */
#include "offroad_sound.h"

/* Stop the effects of player 0 or 1, or of both (2). The explicit case 2
   shapes the retail decision tree. */
void SoundStopPlayer(s32 player)
{
    s16 *slots;

    switch (player) {
    case 0:
        slots = gPlayer1Slots;
        break;
    case 1:
        slots = gPlayer2Slots;
        break;
    case 2:
    default:
        slots = gEffectSlots;
        break;
    }
    while (*slots != -1) {
        SoundStopSlot(*slots++);
    }
}
