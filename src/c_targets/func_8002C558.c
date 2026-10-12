/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800971C0;
extern Vec3f D_80090468;
extern u32 D_8007F96C;
extern s32 func_8003E2C8(s32, s32);
extern void func_8004C468(u32 *);
extern s32 func_80047F40(s32);
extern s32 func_800475D4(s32, u8, float);
extern u32 *func_80004248(u32 *);
extern void func_80043EBC(u32 callback, s32 delay);

void func_8002C558(void)
{
    if (D_800971C0 != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
        u32 *node;

        *(Vec3f *)((u32 *)D_80106000[5] + 12) = D_80090468;
        ((u32 *)D_80106000[5])[2] = D_80106000[7];
        ((u32 *)D_80106000[5])[4] = D_80106000[8];
        if ((s32)((u32 *)D_80106000[5])[2] < 0
            || (((u32 *)D_80106000[5])[2] = func_8003E2C8(((u32 *)D_80106000[5])[2], D_80106000[6]),
                ((u32 *)D_80106000[5])[2] & mask)) {
            func_8004C468((u32 *)D_80106000[5]);
            if (func_80047F40(147) == -1) {
                func_800475D4(147, 255, 1.0f);
            }
        }
        node = func_80004248((u32 *)D_80106000[5]);
        if (node != 0) {
            node[2] &= 0x7FFFFFFF;
        }
        if (((u32 *)D_80106000[5])[22] == (u32)D_80106000) {
            u32 *task = (u32 *)((u32 *)D_80106000[5])[22];

            ((u32 *)D_80106000[5])[22] = 0;
            ((u32 *)task[5])[5] &= ~D_8007F96C;
        }
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    func_80043EBC(D_80106000[1], 1);
}
