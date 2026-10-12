/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile s32 D_8012C220, D_801067CC;

/* Spin until both words become negative. */
s32 func_8004F6CC(void)
{
    while (D_8012C220 >= 0 || D_801067CC >= 0) {
    }
    return 0;
}
