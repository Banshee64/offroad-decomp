/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

/* Apply the fixed half-cycle phase offset before rebuilding the orientation. */
void AngleCosLerp(u32 phase)
{
    AngleSinLerp(phase + 0x40000000U);
}
