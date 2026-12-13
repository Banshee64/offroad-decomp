/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 D_80084A7C; /* set once here, never read */

void func_800513F0(void) {
    if (D_80084A7C == 0) {
        D_80084A7C = 1;
    }
}
