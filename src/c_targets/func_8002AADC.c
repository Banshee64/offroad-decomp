/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern u32 D_8007F96C;
extern void func_8004C658(u32 *);
extern void func_80043FF0(void);

void func_8002AADC(u32 *object)
{
    object[5] &= ~D_8007F96C;
    object[22] = 0;
    func_8004C658(object);
    func_80043FF0();
}
