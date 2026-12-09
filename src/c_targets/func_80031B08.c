/* kmc-flags: -g */
/* Apply five unsigned parameter values to the runtime tuning fields. */
#include "offroad_dma_matching.h"
#define SCALED(v, factor) ((float)(v) * (factor))
void RacerApplyTuning(u32 *object, u32 *values)
{
    float *fields = (float *)object;
    object[0x2C8 / 4] = values[0];
    fields[0x2D0 / 4] += SCALED(values[4], 0.06f);
    fields[0x2CC / 4] += SCALED(values[3], 0.085f);
    fields[0x2DC / 4] -= SCALED(values[3], 0.04f);
    fields[0x2D8 / 4] += SCALED(values[1], 0.015f);
    {
        float scaled = SCALED(values[2], 2.3466666f);
        fields[0x2E4 / 4] = scaled;
        if (fields[0x2DC / 4] < 0.5f) fields[0x2DC / 4] = 0.5f;
    }
}
#undef SCALED
