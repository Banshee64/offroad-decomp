/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_800903E0, D_800907E8, D_8012C24C;

/* Derive two coefficients from the square of D_800903E0. */
void func_80002DF0(void)
{
    float squared = D_800903E0 * D_800903E0;
    D_800907E8 = squared * 0.19999999f + 0.75f;
    D_8012C24C = squared * -0.17000002f + 0.27f;
}
