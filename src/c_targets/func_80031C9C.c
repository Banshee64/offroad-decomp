/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x2C8];
    s32 nitroCount;
    u8 unk2CC[0x2F4 - 0x2CC];
} Racer; /* 0x2F4 bytes */

extern float gDifficulty;   /* base difficulty */
extern float gTuningWeights[]; /* per-value weights */
extern u32 gTunedValues[];
extern void RacerApplyTuning(Racer *, u32 *);

/* Blend the base difficulty (gDifficulty, squared at 70%) towards its full
   value by progress^2, scale the five tuning values by it (keeping at
   least progress^2 times the caller's values) and apply them with
   RacerApplyTuning; nitroCount is raised to at least 2. */
void RacerTuneByDifficulty(Racer *racer, u32 *values, float progress)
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
    RacerApplyTuning(racer, gTunedValues);
    if (racer->nitroCount < 2) {
        racer->nitroCount = 2;
    }
}
