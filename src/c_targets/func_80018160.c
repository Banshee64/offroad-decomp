/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x10];
    s32 key;
    u8 unk14[0x2F4 - 0x14];
} Record80103BF0; /* 0x2F4 bytes */

extern Record80103BF0 D_80103BF0[];
extern s32 D_80102210;
extern s32 D_8006DA10;
extern s32 D_800D5310[];
extern s32 D_8010227C[];
extern void func_800475FC(s32, u8, float, s32);

/* In mode 3, find the slot whose record key matches and forward `level`
   (reduced by 16 or 8 for slot states 2 and 1) to func_800475FC. */
s32 func_80018160(s32 a, s32 key, s32 level)
{
    s32 slot;
    s32 i;

    if (D_80102210 != 3) {
        return 0;
    }
    slot = -1;
    for (i = 0; i < D_8006DA10; i++) {
        if (key == D_80103BF0[D_800D5310[i]].key) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return 0;
    }
    if (D_8010227C[slot] == 2) {
        level -= 16;
    } else if (D_8010227C[slot] == 1) {
        level -= 8;
    }
    func_800475FC(a, level, 1.0f, slot);
    return 1;
}
