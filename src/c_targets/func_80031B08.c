/* kmc-flags: -g */
/* Apply a player's five tuning values to a racer: nitroCount = value 0,
   boost += v4 * 0.06, droopRate += v3 * 0.085, gripScale -= v3 * 0.04
   (floor 0.5), torqueScale += v1 * 0.015, speedBonus = v2 * 2.3466666. */
#include "offroad_dma_matching.h"
#include "offroad_race.h"
#define SCALED(v, factor) ((float)(v) * (factor))
void RacerApplyTuning(Racer *racer, RaceTuning *tuning)
{
    racer->nitroCount = tuning->value[0];
    racer->boost += SCALED(tuning->value[4], 0.06f);
    racer->droopRate += SCALED(tuning->value[3], 0.085f);
    racer->gripScale -= SCALED(tuning->value[3], 0.04f);
    racer->torqueScale += SCALED(tuning->value[1], 0.015f);
    {
        float scaled = SCALED(tuning->value[2], 2.3466666f);
        racer->speedBonus = scaled;
        if (racer->gripScale < 0.5f) racer->gripScale = 0.5f;
    }
}
#undef SCALED
