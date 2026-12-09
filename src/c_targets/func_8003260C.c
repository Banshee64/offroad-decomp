#include "offroad_types.h"
extern s32 gNumRacers;
extern s32 *D_80105FA4[];
s32 RaceLastPlaceBeyond(s32 threshold)
{
    return threshold < D_80105FA4[gNumRacers][13];
}
