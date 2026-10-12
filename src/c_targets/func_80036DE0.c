/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x24 - 0x4];
    float unk24;
    u8 unk28[0xD8 - 0x28];
    float unkD8;
    u8 unkDC[0x100 - 0xDC];
    s32 unk100;
    u8 unk104[0x2C8 - 0x104];
    s32 unk2C8;
    u8 unk2CC[0x2F4 - 0x2CC];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80101B28;
extern s32 D_8009632C;
extern u32 D_8006D9DC;
extern s32 D_8012C594;
extern Record80103BF0 D_80103BF0[];
extern void func_80019FBC(Record80103BF0 *);
extern void func_80007914(void);
extern void func_800473C4(s32);
extern void func_80036FAC(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Scheduler task: once D_80101B28 is set, flag every record whose float
   0xD8 reached 4000 (0x800000, clearing word 0x100) or else whose float
   0x24 exceeds 0.8 (0x400000, bumping word 0x2C8 and calling
   func_80019FBC), mirroring bit 1 records into D_8006D9DC (0x1000 /
   0x800). Then hands over to func_80036FAC; otherwise waits a tick. */
void func_80036DE0(void)
{
    s32 i;
    Record80103BF0 *rec;

    if (D_80101B28 != 0) {
        for (i = 0; i < D_8009632C; i++) {
            if (D_80103BF0[i].unkD8 >= 4000.0f) {
                D_80103BF0[i].unk100 = 0;
                D_80103BF0[i].flags |= 0x800000;
                if (D_80103BF0[i].flags & 2) {
                    D_8006D9DC |= 0x1000;
                }
            } else if (D_80103BF0[i].unk24 > 0.8f) {
                D_80103BF0[i].flags |= 0x400000;
                if (D_80103BF0[i].flags & 2) {
                    D_8006D9DC |= 0x800;
                }
                rec = &D_80103BF0[i];
                rec->unk2C8 = D_80103BF0[i].unk2C8 + 1;
                func_80019FBC(rec);
            }
        }
        func_80007914();
        func_800473C4(D_8012C594);
        func_80043EBC((u32)func_80036FAC, 0);
    } else {
        func_80043EBC(D_80106000[1], 1);
    }
}
