/* kmc-flags: -g */
#include "offroad_types.h"
extern float gDifficulty, gCatchUpBase, gCatchUpGain;

/* Derive two coefficients from the square of gDifficulty. */
void AiInitCatchUp(void)
{
    float squared = gDifficulty * gDifficulty;
    gCatchUpBase = squared * 0.19999999f + 0.75f;
    gCatchUpGain = squared * -0.17000002f + 0.27f;
}
