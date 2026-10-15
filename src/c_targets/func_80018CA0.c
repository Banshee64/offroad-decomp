/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 steer;
    s32 throttle;
    s32 brake;
    s32 item;
} Controls;

typedef struct {
    u32 flags;
    u8 unk4[0xC - 0x4];
    s32 slot;
    u8 unk10[0x20 - 0x10];
    Controls ctrl;
    u8 unk30[0x2C4 - 0x30];
    s32 unk2C4;
    u8 unk2C8[0x2F4 - 0x2C8];
} Racer;

typedef struct {
    u32 header;
    u32 unk4;
    u8 unk8[0xC - 0x8];
    u32 flags;
    Controls ctrl;
    s32 unk20;
} Packet;

extern s32 D_800D5310[];
extern Racer D_80103BF0[];
extern s32 D_80101B28;
extern volatile Controls D_80103A68[];
extern s32 D_80088160;
extern volatile u32 D_801021FC[];
extern s32 D_800D5920;
extern float D_8006D1D0;
extern Packet *D_8008277C;
extern s32 D_80102210;
extern u32 D_8012C33C;
extern s32 D_80095998;
extern s32 D_80094970;
extern s32 D_8015E5D0;
extern s32 D_800963B8;
extern u32 D_80102238;
extern s32 D_8010394C;
extern s32 D_80092954;
extern s32 func_8003142C(Racer *);
extern void func_80001CB0(Racer *, volatile Controls *);

void func_80018CA0(s32 player)
{
    Racer *r = &D_80103BF0[D_800D5310[player]];
    s32 id = func_8003142C(r);
    s32 btn;
    s32 off;
    u32 head;

    if (r->flags & 0x40000000) {
        if (D_80101B28 != 0) {
            if (r->flags & 0x20000000) {
                if (D_80103A68[id].item != 0) {
                    D_80088160 = D_80103A68[id].item;
                }
                btn = D_801021FC[id] & 0x3C00;
                if (D_800D5920 != 0) {
                    btn ^= 0x3C00;
                }
                switch (btn) {
                case 0x2000:
                    D_80103A68[id].item = 1;
                    break;
                case 0x1000:
                    D_80103A68[id].item = 2;
                    break;
                case 0x800:
                    D_80103A68[id].item = 3;
                    break;
                case 0x400:
                    D_80103A68[id].item = 4;
                    break;
                default:
                    D_80103A68[id].item = 0;
                    break;
                }
                if (D_80088160 != 0 && D_80103A68[id].item != 0) {
                    if (D_80103A68[id].item < D_80088160) {
                        r->unk2C4 = 30;
                        r->flags |= 0x400;
                    } else if (D_80088160 < D_80103A68[id].item) {
                        r->flags |= 0x2000;
                    }
                }
            } else {
                func_80001CB0(r, &D_80103A68[id]);
            }
        } else {
            D_80088160 = 0;
            D_80103A68[id].item = 0;
            D_8006D1D0 = 1.0f;
        }
    }
    off = r->slot;
    D_8008277C[off].header = D_8012C33C | (D_80102210 << 4) | 3;
    if (D_80095998 != 0) {
        D_8008277C[off].header = D_8012C33C | (D_80102210 << 4) | 0x103;
    }
    if (D_80094970 != 0) {
        D_8008277C[off].header |= 0x800;
    }
    if (D_8015E5D0 != 0) {
        D_8008277C[off].header |= 0x200;
    }
    D_8008277C[off].unk4 = (D_800963B8 << 16) | D_80102238;
    D_8008277C[off].flags = r->flags;
    D_8008277C[off].unk20 = D_8010394C;
    if (r->flags & 0x40000000) {
        D_8008277C[off].ctrl = D_80103A68[id];
    } else {
        D_8008277C[off].ctrl = r->ctrl;
    }
    D_80092954 = 0;
}
