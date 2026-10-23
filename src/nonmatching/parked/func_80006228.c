/* Parked non-matching draft (2026-10-16): asm_diff 2900 (from 4055).
 * dist doubles as the D_8007F8E0 temporary and the three probe results use
 * their own variable, as in retail (f20 is reused for dist; the results stay
 * in f0). Left: retail moves h, x2, z2 and y2 into s-registers (s5, s2, s6,
 * s4) around the calls; this draft keeps h in f30.
 * 2026-10-22 (pass 33): kscore 110/58 masked -> 82/27. The probe cell id
 * is loaded into i early (multiply-assigned) and copied to k just before
 * the target update (retail's early load, late stack store); h is loaded
 * before the D_80095F88 reset; `t = g - 0.15f` (t is global) gives retail's
 * f0/f12 roles; statement order from a 400-sample dependency-valid search.
 * Left: reload spills y1 (f28 -> s6) where retail keeps y1 in f22 and moves
 * h to s5. */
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
    Racer *r;
    s32 base;
    s32 target;
    s32 k;
    s32 i;
    s32 *table;
    float *m;
    float dist;
    float cx;
    float z2;
    float y1;
    float fy;
    float g;
    float t;
    float dx;
    float dy;
    float h;
    float dz;
    float cz;
    float y2;
    float cy;
    float x2;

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
    i = D_80096AA0[D_801001F4].cell;
    h = D_80102288[D_801001F4].unkC;
    D_80095F88[D_801001F4] = 0;
    m = D_8007F8A8;
    dist = D_8007F8E0;
    fy = (s32)dist;
    cx = D_80100100->x - m[1] * 215.00002f + m[2] * fy;
    dy = m[4] * 268.8f;
    h -= dist;
    cz = D_80100100->z - m[9] * 215.00002f + m[10] * fy;
    dx = m[0] * 268.8f;
    dz = m[8] * 268.8f;
    z2 = cz - dz;
    cy = D_80100100->y - m[5] * 215.00002f + m[6] * fy;
    y2 = cy - dy;
    x2 = cx - dx;
    y1 = cy + dy;
    target -= D_80102288[D_801001F4].value;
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
    g = 0.2f;
    if (D_801067C4[D_801001F4] != 0) {
        g = 0.5f;
    }
    D_80102288[D_801001F4].value += (s32)(target * g);
}
