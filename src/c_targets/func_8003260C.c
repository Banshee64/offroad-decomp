#include "offroad_racer.h"
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
s32 RaceLastPlaceBeyond(s32 threshold)
{
    return threshold < gRacersByPlace[gNumRacers - 1]->section;
}
