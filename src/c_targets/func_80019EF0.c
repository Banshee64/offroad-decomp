/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_sound.h"
#include "offroad_racer.h"
extern u32 gNumPlayers, gPlayerRacers[];
extern Racer gRacers[];
extern s32 RacerRequestNitro(Racer *);
/* Nitro button for player index: when the racer can take a nitro (RacerRequestNitro),
   play sound 0x123 in the player's slots. Player 2 does nothing in a one-player game. */
void PlayerNitroButton(u32 player)
{
    u32 skip = (gNumPlayers == 1) & (player == 1);
    if (!skip) {
        Racer *racer = &gRacers[gPlayerRacers[player]];
        if (RacerRequestNitro(racer)) SoundPlayScaledForPlayer(0x123, 0xEF, 1.0f, player);
    }
}
