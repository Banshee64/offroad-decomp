/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern u32 D_8007F96C;
extern s32 D_8006D464;
extern s32 D_80096984;
extern s32 func_8002A67C(s32, float);
extern float func_8003DE0C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern void func_8004C658(u32 *);
extern void func_8004C468(u32 *);
extern void func_80043EBC(u32 callback, s32 delay);

void func_8002BC60(void)
{
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    float ground;

    ground = D_800969AC * 35791396.0f;
    ((u32 *)D_80106000[5])[16] += (s32)ground;
    if (func_8002A67C(2, 0.5f) != 0) {
        u32 *object = (u32 *)D_80106000[5];

        object[5] &= ~D_8007F96C;
        ((u32 *)D_80106000[5])[22] = 0;
        func_8004C658((u32 *)D_80106000[5]);
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    ground = func_8003DE0C(((float *)D_80106000[5])[12], ((float *)D_80106000[5])[14], &D_80106000[10], D_8006D464,
                           &D_80106000[11], &D_80106000[12]);
    if (ground != 1.17549421e-38f) {
        s32 value = func_8003E38C(D_80106000[11], D_80096984, D_80106000[10], ((u32 *)D_80106000[5])[2]);
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */

        if (value < 0 && (((u32 *)D_80106000[5])[2] & mask)) {
            func_8004C468((u32 *)D_80106000[5]);
        }
        ((u32 *)D_80106000[5])[2] = value;
    }
    func_80043EBC(D_80106000[1], 1);
}
