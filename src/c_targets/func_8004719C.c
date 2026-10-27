/* kmc-flags: -g */
/* Trigger the update only when flag 0x100 is set and the signed count is at least 15. */
#include "offroad_types.h"
/* Input flag words, volatile as in func_80047030; the volatile load is why
   retail materialises the address and leaves every delay slot empty. */
extern volatile u32 D_801021FC[];
extern s32 D_8012C2D0;
extern void func_8004714C(void);

void func_8004719C(void)
{
    if ((D_801021FC[0] & 0x100) && D_8012C2D0 >= 15) func_8004714C();
}
