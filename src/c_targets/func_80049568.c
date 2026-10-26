/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *func_80044510(u32 *);
extern u32 D_801001D8, D_8012C200, D_80090430;
u32 *func_80049568(u32 *description)
{
    u32 *object = func_80044510(description);
    u32 a, b, c, f;
    b = D_8012C200;
    f = object[5];
    a = D_801001D8;
    c = D_80090430;
    object[18] = b;
    object[20] = a;
    object[19] = c;
    if (f & 0x23000000) object[5] = f & ~0x23000000;
    return object;
}
