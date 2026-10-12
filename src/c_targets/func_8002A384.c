/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern void func_80043FF0(void);

/* Place the context object at a fixed position and clear its active flags. */
void func_8002A384(void)
{
    u32 *object = (u32 *)D_80106000[5];
    float *position = (float *)object;

    position[12] = -37815.85f;
    position[13] = -53810.06f;
    position[14] = 249865.19f;
    object[22] = 0;
    object[5] &= ~D_8007F96C;
    func_80043FF0();
}
