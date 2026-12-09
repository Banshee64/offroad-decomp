/* kmc-flags: -g */
#include "offroad_types.h"

extern float gDifficulty;   /* base difficulty */
extern float gTuningWeights[]; /* per-value weights */
extern u32 gTunedValues[];
extern void RacerApplyTuning(u8 *, u32 *);

/* Blend the base difficulty (gDifficulty, squared at 70%) towards its full
   value by progress^2, scale the five tuning values by it (keeping at
   least progress^2 times the caller's values) and apply them with
   RacerApplyTuning; word 0x2C8 is raised to at least 2. */
void RacerTuneByDifficulty(u8 *object, u32 *values, float progress)
{
    float base;
    float weighted;
    float squared;
    float blend;
    u32 *out;
    float *weights;
    u32 i;
    u32 initial;

    base = gDifficulty; weighted = base * base * 0.7f;
    squared = progress * progress;
    blend = weighted + squared * (base - weighted);
    i = 0;
    out = gTunedValues;
    weights = gTuningWeights;
    for (; i < 5; i++) {
        initial = (s32)(blend * *weights);
        *out = initial;
        if (initial < (u32)(s32)(squared * (float)*values + 0.5f)) {
            *out = (s32)(squared * (float)*values + 0.5f);
        }
        out++;
        values++;
        weights++;
    }
    RacerApplyTuning(object, gTunedValues);
    if (*(s32 *)(object + 0x2C8) < 2) {
        *(s32 *)(object + 0x2C8) = 2;
    }
}
