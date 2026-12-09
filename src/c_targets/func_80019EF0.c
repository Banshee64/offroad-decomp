/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_sound.h"
#include "offroad_racer.h"
extern u32 gNumPlayers, gPlayerRacers[];
extern Racer gRacers[];
extern s32 RacerRequestNitro(Racer *);
void PlayerNitroButton(u32 index)
{
    u32 skip = (gNumPlayers == 1) & (index == 1);
    if (!skip) {
        Racer *model = &gRacers[gPlayerRacers[index]];
        if (RacerRequestNitro(model)) SoundPlayScaledForPlayer(0x123, 0xEF, 1.0f, index);
    }
}
