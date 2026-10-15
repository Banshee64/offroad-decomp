/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float steer;
    float throttle;
    float brake;
    s32 item;
} Controls;

typedef struct {
    u8 unk0[2];
    u8 accel;
    u8 brake;
    u8 itemUp;
    u8 itemDown;
    u8 use;
    u8 gear;
    u8 unk8;
    u8 unk9;
} ButtonMap; /* 10 bytes */

extern u32 D_800903D0[];
extern u8 D_800903D4[];
extern volatile u32 D_801021FC[];
extern volatile u32 D_800903BC[];
extern volatile u32 D_8006D000[];
extern u32 D_8006D06C[];
extern u32 D_80097120[];
extern s32 D_80105D98[];
extern volatile Controls D_80103A68[];
extern ButtonMap D_8010334C[];
extern ButtonMap D_80103338[];
extern s32 D_80102210;
extern s32 D_8006D008;
extern s32 D_8006EC20;
extern s32 D_80101B28;
extern s32 func_8004D910(u8 *);
extern void func_80011748(u32 *, s32, ButtonMap *);
extern void func_80019EF0(s32);

/* Per-frame controller mapping for both players: reads the pads, maps the
   configured buttons (map[i], two layouts) to the input flags D_801021FC and
   the analog throttle/brake in D_80103A68, cycles the gear flag, records
   newly pressed flags in D_800903BC and steps the selected item. */
void func_800111EC(void)
{
    ButtonMap *map;
    s32 i;

    D_800903D0[0] = func_8004D910(D_800903D4);
    D_801021FC[0] = D_801021FC[1] = 0;
    if (D_80102210 != 3 || !(D_8006D008 & 1) || D_8006EC20 != 0) {
        map = D_8010334C;
    } else {
        map = D_80103338;
    }
    for (i = 0; i < 2; i++) {
        func_80011748(D_800903D0, i, map);
        if (D_800903D0[i] & (1 << map[i].accel)) {
            D_801021FC[i] |= 0x20;
            D_80103A68[i].throttle = 1.0f;
        } else {
            D_80103A68[i].throttle = 0.0f;
        }
        if (D_800903D0[i] & (1 << map[i].brake)) {
            D_801021FC[i] |= 0x10000;
            D_80103A68[i].brake = 1.0f;
        } else {
            D_80103A68[i].brake = 0.0f;
        }
        if (D_800903D0[i] & (1 << map[i].itemUp)) {
            D_801021FC[i] |= 0x08000000;
        } else if (D_800903D0[i] & (1 << map[i].itemDown)) {
            D_801021FC[i] |= 0x10000000;
        }
        if (D_800903D0[i] & (1 << map[i].gear)) {
            if (!(D_8006D000[i] & 0x700000)) {
                switch (D_80097120[i]) {
                case 0x100000:
                    D_80097120[i] = 0x200000;
                    break;
                case 0x200000:
                    D_80097120[i] = 0x400000;
                    break;
                case 0x400000:
                    D_80097120[i] = 0x100000;
                    break;
                default:
                    D_80097120[i] = 0x100000;
                    break;
                }
            }
            D_801021FC[i] |= D_80097120[i];
        }
        if (D_800903D0[i] & 0x800) {
            D_801021FC[i] |= 4;
        }
        if (D_800903D0[i] & (1 << map[i].use)) {
            D_801021FC[i] |= 0x40000000;
        }
        if (D_800903D0[i] & (1 << map[i].unk8)) {
            D_801021FC[i] |= 0x20000;
        }
        if (D_800903D0[i] & (1 << map[i].unk9)) {
            D_801021FC[i] |= 0x20000000;
        }
        D_800903BC[i] = D_801021FC[i] ^ (D_8006D000[i] & D_801021FC[i]);
        D_8006D000[i] = D_801021FC[i];
        if (D_8006EC20 == 0) {
            if ((D_800903BC[i] & 0x40000000) && D_80102210 == 3 && (D_8006D008 & 1) && D_80101B28 != 0) {
                func_80019EF0(i);
            }
            if (D_80105D98[i] != 0) {
                if (D_800903BC[i] & 0x08000000) {
                    if (D_80103A68[i].item < 4) {
                        D_80103A68[i].item++;
                    }
                } else if (D_800903BC[i] & 0x10000000) {
                    if (D_80103A68[i].item >= 2) {
                        D_80103A68[i].item--;
                    }
                } else if (D_80103A68[i].item == 0) {
                    D_80103A68[i].item = 1;
                }
            }
        }
        if (D_80105D98[i] != 0 && D_80103A68[i].item >= 0) {
            D_801021FC[i] |= D_8006D06C[D_80103A68[i].item];
        }
    }
}
