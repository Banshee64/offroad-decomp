/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_sound.h"
extern u32 gNumPlayers, gPlayerRacers[], gRacers[];
extern s32 RacerRequestNitro(u32 *);
void PlayerNitroButton(u32 index)
{
    u32 skip = (gNumPlayers == 1) & (index == 1);
    if (!skip) {
        u32 *model = gRacers + gPlayerRacers[index] * 189;
        if (RacerRequestNitro(model)) SoundPlayScaledForPlayer(0x123, 0xEF, 1.0f, index);
    }
}
