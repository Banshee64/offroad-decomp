/* PARKED near miss (2026-10-12): asm_diff penalty 730. D_80103A68 (pad state)
 * and D_801021FC (buttons) must be volatile. Remaining: retail loads
 * p->flags before the e->unk20 store (mine keeps source order), the
 * slot*36 / D_8008277C load order, and the memcpy source register. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
} Pad16; /* 16 bytes */

typedef struct Player Player;
struct Player {
    u32 flags;
    u8 pad4[0x8];
    s32 slot;
    u8 pad10[0x10];
    Pad16 unk20;
    u8 pad30[0x294];
    s32 unk2C4;
    u8 pad2C8[0x2C];
}; /* 0x2F4 bytes */

typedef struct {
    u32 flags;
    u32 unk4;
    u8 unk8[4];
    u32 unkC;
    Pad16 unk10;
    u32 unk20;
} Entry8008277C; /* 36 bytes */

#define ENTRY(slot) ((Entry8008277C *)((slot) * sizeof(Entry8008277C) + (u32)D_8008277C))

extern Player D_80103BF0[];
extern s32 D_800D5310[];
extern volatile Pad16 D_80103A68[];
extern volatile u32 D_801021FC[];
extern Entry8008277C *D_8008277C;
extern s32 D_80101B28, D_80088160, D_800D5920;
extern float D_8006D1D0;
extern u32 D_8012C33C, D_80102210, D_80095998, D_80094970, D_8015E5D0;
extern u32 D_800963B8, D_80102238;
extern u32 D_8010394C[];
extern s32 D_80092954;
extern s32 func_8003142C(Player *);
extern void func_80001CB0(Player *, Pad16 *);
extern void func_80061B34(void *, void *, s32);

void func_80018CA0(s32 i)
{
    Player *p = &D_80103BF0[D_800D5310[i]];
    s32 pad = func_8003142C(p);
    s32 buttons;
    u32 f;
    Entry8008277C *e;
    s32 slot;
    u32 off;

    if (p->flags & 0x40000000) {
        if (D_80101B28 != 0) {
            if (p->flags & 0x20000000) {
                if (D_80103A68[pad].unkC != 0) {
                    D_80088160 = D_80103A68[pad].unkC;
                }
                buttons = D_801021FC[pad] & 0x3C00;
                if (D_800D5920 != 0) {
                    buttons ^= 0x3C00;
                }
                switch (buttons) {
                case 0x2000:
                    D_80103A68[pad].unkC = 1;
                    break;
                case 0x1000:
                    D_80103A68[pad].unkC = 2;
                    break;
                case 0x800:
                    D_80103A68[pad].unkC = 3;
                    break;
                case 0x400:
                    D_80103A68[pad].unkC = 4;
                    break;
                default:
                    D_80103A68[pad].unkC = 0;
                    break;
                }
                if (D_80088160 != 0 && D_80103A68[pad].unkC != 0) {
                    if (D_80103A68[pad].unkC < D_80088160) {
                        p->unk2C4 = 30;
                        p->flags |= 0x400;
                    } else if (D_80088160 < D_80103A68[pad].unkC) {
                        p->flags |= 0x2000;
                    }
                }
            } else {
                func_80001CB0(p, (Pad16 *)&D_80103A68[pad]);
            }
        } else {
            D_80088160 = 0;
            D_80103A68[pad].unkC = 0;
            D_8006D1D0 = 1.0f;
        }
    }
    slot = p->slot;
    e = ENTRY(slot);
    f = D_8012C33C | (D_80102210 << 4);
    e->flags = f | 3;
    if (D_80095998 != 0) {
        e->flags = f | 0x103;
    }
    if (D_80094970 != 0) {
        ENTRY(slot)->flags |= 0x800;
    }
    if (D_8015E5D0 != 0) {
        ENTRY(slot)->flags |= 0x200;
    }
    e = ENTRY(slot);
    e->unk4 = (D_800963B8 << 16) | D_80102238;
    e->unk20 = D_8010394C[0];
    e->unkC = p->flags;
    if (p->flags & 0x40000000) {
        func_80061B34(&e->unk10, (Pad16 *)&D_80103A68[pad], 16);
    } else {
        e->unk10 = p->unk20;
    }
    D_80092954 = 0;
}
