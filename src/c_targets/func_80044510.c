/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 *D_8007F834;
extern u32 *D_80092950;
extern u32 *D_800D426C;
extern u32 *D_8012C334;
extern u32 D_8007F9BC;

/* Allocate a smaller model object from its dedicated free list. */
u32 *func_80044510(u32 *template)
{
    u32 *object = D_8007F834;
    u32 *result = 0;

    if (object == 0) {
        D_8007F9BC++;
        return 0;
    }
    result = (u32 *)object[0];
    D_80092950 = object;
    D_800D426C = template;
    D_8007F834 = result;
    object[0x14 / 4] = template[0];
    template = (u32 *)template[1];
    result = object;
    object[0x00 / 4] = 0;
    object[0x0C / 4] = 0;
    object[0x04 / 4] = 0;
    object[0x08 / 4] = 0;
    object[0x10 / 4] = 0;
    object[0x58 / 4] = 0;
    object[0x5C / 4] = 255;
    D_8012C334 = object;
    object[0x54 / 4] = (u32)template;
    return result;
}
