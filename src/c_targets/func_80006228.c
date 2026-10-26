/* Camera height/pitch update (2,316 bytes): blends the yaw target from the
 * racer's lane, then probes the ground under three points of the camera
 * (func_80006B34) and eases the pitch towards the nearest clearance.
 * Matching notes:
 * - k (the probe's cached cell, passed by address) is seeded from the
 *   racer's cell in its own local n: retail loads it early into a0 and
 *   stores it to k's stack slot just before the first probe. The old draft
 *   never initialised k.
 * - The truncated camera distance goes through the loop counter i
 *   (`i = D_8007F8E0;` then `m[2] * i`): retail's mfc1/mtc1 pair uses the
 *   loop counter's register a2, and with i global the index temporaries
 *   take retail's a1/a3/v1.
 * - h = c - D_8007F8E0 with c loaded early (before the D_80095F88 reset)
 *   in its own local and D_8007F8E0 read again: the separate temporaries
 *   give retail's f22/f20, and with only two refs h is the register
 *   reload spills (f30 spill, h in s5) instead of y1.
 * - The final 0.2/0.5 scale has its own local sc (f2), not g (f12).
 * - Statement order of the probe set-up block and the declaration order
 *   (pseudo numbers, allocation ties) come from dependency-checked
 *   searches; a host differential test (2,000 seeds) shows the same
 *   behaviour as the draft with k initialised. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
} CamRecord; /* 44 bytes */

typedef struct {
    u8 unk0[0x44];
    u32 flags;
    u8 unk48[0x68 - 0x48];
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0x34 - 0x4];
    s32 cell;
    u8 unk38[0x58 - 0x38];
    float lane;
    u8 unk5C[0x124 - 0x5C];
    Wheel wheel[4];
    u8 unk2C4[0x2F4 - 0x2C4];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

typedef struct {
    u8 unk0[0x1C];
    s32 unk1C;
    u8 unk20[0x40 - 0x20];
    s32 unk40;
} Object;

typedef struct {
    u8 unk0[0xC];
    u32 flags;
} Surface;

typedef struct {
    u8 unk0[0x3C];
    float x;
    float y;
    float z;
} Camera;

extern s32 D_801001F4;
extern s32 D_800D5310[];
extern Racer D_80103BF0[];
extern Racer D_80096AA0[];
extern s32 D_800970BC[];
extern Object *D_80105F18[];
extern u32 D_80095F88[];
extern Cell *D_80103AFC;
extern float D_800971D4[];
extern CamRecord D_80102288[];
extern s32 D_801067C4[];
extern s32 D_8010227C[];
extern s32 *D_8006C1B0[];
extern float *D_8007F8A8;
extern float D_8007F8E0;
extern Camera *D_80100100;
extern Surface *D_801001DC[];
extern float D_800963A0[];
extern s32 D_8012C594;
extern void func_80006078(CamRecord *, s32);
extern s32 func_80042868(float, float);
extern float func_80006B34(float, float, s32 *);

void func_80006228(CamRecord *src)
{
    float c;
    s32 target;
    float dz;
    Racer *r;
    s32 k;
    float z2;
    s32 base;
    s32 i;
    float dx;
    float dist;
    float g;
    float t;
    float y1;
    float cx;
    float cy;
    float sc;
    float *m;
    float y2;
    float x2;
    s32 *table;
    float dy;
    s32 n;
    float cz;
    float h;

    func_80006078(src, 0);
    r = &D_80103BF0[D_800D5310[D_801001F4]];
    base = D_800970BC[D_801001F4];
    if ((r->flags | D_80096AA0[D_801001F4].flags) & 0x100) {
        base -= 0x80000000;
    }
    target = src->unk4;
    base -= D_80105F18[D_801001F4]->unk40;
    if ((D_80095F88[D_801001F4] |= D_80103AFC[D_80096AA0[D_801001F4].cell].flags & 2) == 0) {
        r = &D_80103BF0[D_800D5310[D_801001F4]];
        for (i = 0; i < 4; i++) {
            D_80095F88[D_801001F4] |= r->wheel[i].flags;
        }
    }
    if (D_80095F88[D_801001F4] != 0) {
        g = D_80096AA0[D_801001F4].lane;
        if (g <= 0.5f) {
            t = g - 0.15f;
            k = func_80042868(t * D_800971D4[D_801001F4], D_80102288[D_801001F4].unkC);
            if (D_80096AA0[D_801001F4].flags & 0x100) {
                k = -k;
                goto far;
            }
        near:
            base += k;
            if (base < target) {
                D_801067C4[D_801001F4] = 0;
                target = base;
            }
        } else {
            t = g - 0.85f;
            k = func_80042868(t * D_800971D4[D_801001F4], D_80102288[D_801001F4].unkC);
            if (D_80096AA0[D_801001F4].flags & 0x100) {
                k = -k;
                goto near;
            }
        far:
            base += k;
            if (target < base) {
                target = base;
            }
        }
    }
    target = (s32)((float)(target - D_80102288[D_801001F4].unk4) * 0.05f);
    if (target > 0x038E38E5) {
        target = 0x038E38E5;
    } else if (target < -0x038E38E5) {
        target = -0x038E38E5;
    }
    D_80102288[D_801001F4].unk4 += target;
    target = src->value;
    table = D_8006C1B0[D_8010227C[D_801001F4]];
    if (table != 0) {
        target += table[D_80105F18[D_801001F4]->unk1C];
    }
    n = D_80096AA0[D_801001F4].cell;
    i = D_8007F8E0;
    c = D_80102288[D_801001F4].unkC;
    m = D_8007F8A8;
    h = c - D_8007F8E0;
    D_80095F88[D_801001F4] = 0;
    cx = D_80100100->x - m[1] * 215.00002f + m[2] * i;
    cz = D_80100100->z - m[9] * 215.00002f + m[10] * i;
    dy = m[4] * 268.8f;
    cy = D_80100100->y - m[5] * 215.00002f + m[6] * i;
    dz = m[8] * 268.8f;
    dx = m[0] * 268.8f;
    target -= D_80102288[D_801001F4].value;
    y1 = cy + dy;
    x2 = cx - dx;
    k = n;
    y2 = cy - dy;
    z2 = cz - dz;
    t = func_80006B34(cx + dx, cz + dz, &k);
    dist = 9000.0f;
    if (t != 1.1754942e-38f) {
        D_80095F88[D_801001F4] |= D_801001DC[D_801001F4]->flags & 0xFF0000;
        if (y1 - t < dist) {
            dist = y1 - t;
        }
    }
    t = func_80006B34(cx, cz, &k);
    if (t != 1.1754942e-38f) {
        D_80095F88[D_801001F4] |= D_801001DC[D_801001F4]->flags & 0xFF0000;
        if (cy - t < dist) {
            dist = cy - t;
        }
    }
    t = func_80006B34(x2, z2, &k);
    if (t != 1.1754942e-38f) {
        D_80095F88[D_801001F4] |= D_801001DC[D_801001F4]->flags & 0xFF0000;
        if (y2 - t < dist) {
            dist = y2 - t;
        }
    }
    dist -= 32.0f;
    if (dist + 64.0f < D_800963A0[D_801001F4]) {
        if ((D_80103AFC[r->cell].flags & 2) && D_8012C594 == 0) {
            if (D_8010227C[D_801001F4] == 2) {
                dist = D_800963A0[D_801001F4] - 960.0f;
            } else if (D_8010227C[D_801001F4] == 1) {
                dist = D_800963A0[D_801001F4] - 480.0f;
            } else {
                dist = D_800963A0[D_801001F4] - 64.0f;
            }
        } else {
            dist = D_800963A0[D_801001F4] - 64.0f;
        }
    }
    D_800963A0[D_801001F4] = dist;
    base = func_80042868(dist, h);
    if (base < (s32)0xE0000000) {
        base = 0xE0000000;
    }
    if (base < target) {
        target = base;
    }
    sc = 0.2f;
    if (D_801067C4[D_801001F4] != 0) {
        sc = 0.5f;
    }
    D_80102288[D_801001F4].value += (s32)(target * sc);
}
