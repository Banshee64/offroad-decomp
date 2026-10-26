/* kmc-flags: -g */
#include "offroad_types.h"
/* Wait until the object is flagged and within range, release it, then play its sound. */
extern u32 D_8007F95C, D_8007F96C;
extern void func_80043FBC(s32, s32), func_80043FF0(void);
extern s32 func_80006C10(u32);
extern u32 *func_80004248(u32 *);
extern void func_800475D4(s32, u8, float);
void func_80028D94(u32 *context, u32 *object)
{
    u32 *owner;
    s32 distance;
    do {
        func_80043FBC(0, 1);
        if (!(object[5] & D_8007F95C)) continue;
        distance = func_80006C10(object[8]);
        if ((s32)context[6] >= distance) break;
    } while (1);
    owner = func_80004248(object);
    object[5] &= ~D_8007F96C;
    if (owner) owner[2] &= 0x7FFFFFFF;
    if (context[7]) func_800475D4(context[7], context[8], 1.0f);
    object[22] = 0;
    func_80043FF0();
}
