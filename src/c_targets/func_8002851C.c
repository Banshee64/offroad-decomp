/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_8007F96C;
extern u32 D_8006D388[], D_8006D2B4[];
extern u32 *D_800D425C;
extern s32 func_8002886C(u32);
extern void func_8002EBBC(void);
extern u32 *func_80043E28(u32, u32);
extern u32 *func_80043CF0(u32, u32);

/* Create missing companion work and attach the optional child task. */
u32 *func_8002851C(u32 *object, u32 slot, u32 group)
{
    u32 index = slot;
    u32 packed;
    u32 *task;
    u32 *child;
    u32 code;
    u32 token;
    s32 present;
    u32 identity;

    object[5] &= ~D_8007F96C;
    packed = (group << 16) | 0xA00;
    present = func_8002886C(D_8006D388[index]);
    task = 0;
    if (!present) {
        task = func_80043E28((u32)(unsigned long)func_8002EBBC, packed);
        if (!task) {
failed:
            return 0;
        }
    }
    code = D_8006D2B4[index];
    D_800D425C = task;
    if (code) {
        child = func_80043CF0(code, packed);
        if (!child) {
            goto failed;
        }
        child[5] = (u32)(unsigned long)object;
        child[24] = 2;
        object[22] = (u32)(unsigned long)child;
        object[5] |= D_8007F96C;
        token = child[3];
    } else {
        token = 0;
    }
    /* The child allocator may replace the published companion pointer. */
    child = D_800D425C;
    if (child) {
        child[6] = token;
        child[5] = (u32)(unsigned long)object;
        identity = D_8006D388[index];
        child[24] = 1;
        child[7] = identity;
    }
    return D_800D425C;
}
