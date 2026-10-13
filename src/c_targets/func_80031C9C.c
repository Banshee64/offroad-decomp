/* kmc-flags: -g */
#include "offroad_types.h"

extern float D_800903E0;   /* base difficulty */
extern float D_80087590[]; /* per-value weights */
extern u32 D_80088280[];
extern void func_80031B08(u8 *, u32 *);

/* Blend the base difficulty (D_800903E0, squared at 70%) towards its full
   value by progress^2, scale the five tuning values by it (keeping at
   least progress^2 times the caller's values) and apply them with
   func_80031B08; word 0x2C8 is raised to at least 2. */
void func_80031C9C(u8 *object, u32 *values, float progress)
{
    float base;
    float weighted;
    float squared;
    float blend;
    u32 *out;
    float *weights;
    u32 i;
    u32 initial;

    base = D_800903E0; weighted = base * base * 0.7f;
    squared = progress * progress;
    blend = weighted + squared * (base - weighted);
    i = 0;
    out = D_80088280;
    weights = D_80087590;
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
    func_80031B08(object, D_80088280);
    if (*(s32 *)(object + 0x2C8) < 2) {
        *(s32 *)(object + 0x2C8) = 2;
    }
}
