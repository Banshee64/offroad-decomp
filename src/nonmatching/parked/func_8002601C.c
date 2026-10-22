/* Parked draft (2026-10-22, pass 29): racer physics sub-step loop (9,056
 * bytes). kscore 12 of 2,263 lines raw, 6 masked. Pass 29 changes (269 -> 12 raw):
 * - The orientation matrices are a struct (Mtx34 { float m[3][4]; }): its
 *   loads are MEM_IN_STRUCT, so sched no longer orders them after the
 *   address-taken k/hit stack stores ((*p)[i][j] loads are not in-struct).
 * - The contact offset is a Vec3f * (p->x/y/z): p[0] was a non-struct MEM.
 * - Per-gear ratios are an array of one-float structs (gear[i].ratio):
 *   COMPONENT_REF over a variable ARRAY_REF goes through get_inner_reference,
 *   which gives retail's base + index addu; ratio[i] gives index + base.
 * - Variables shared as in retail: a = cube, throttle, gear factor, spin and
 *   angvel[0] (f20, reg_n_sets > 1 so its load is not a "birthing" insn);
 *   d = gap/target/fraction (f22); w = suspension sum and ground height (f26).
 * - Ternaries as if/else, compares written len > f08, F4 >= F200, wheel
 *   positions through the D_800920C4/D_80101D64 pointers, unkCC/unkC8 update
 *   after the wheel flag shifts, table stores 1D68/6724/70D8.
 * Left: loop head only. Retail allocates the second unkC8 load to v1, which
 *   needs the D_80095994 -> f54 loads before it in the sched1 order (so
 *   D_80095994 dies first), and puts unk20 (not f54) in f0. All 4,480
 *   dependency-valid orders of the 8 head statements were scored in both
 *   operand orders (best 12 / 14 raw), and so were the index-expression
 *   variants; none gets that sched1 order. extern const tables change
 *   nothing (variable-index array MEMs never get RTX_UNCHANGING_P). */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct {
    float m[3][4];
} Mtx34;

typedef struct {
    float f00;
    float f04;
    float f08;
    float f0C;
    float f10;
    float f14;
    float f18;
    u8 pad1C[0x20 - 0x1C];
    float f20;
    float f24;
    u8 pad28[0x2C - 0x28];
    float f2C;
    u8 pad30[0x54 - 0x30];
    float f54;
    u8 pad58[0x7C - 0x58];
    struct {
        float ratio;
    } gear[5];
    float f90;
    float f94;
    float f98;
    float f9C;
    float fA0;
    float fA4;
    float fA8;
} Params;

typedef struct {
    u32 flags;
    float spin;
    float len;
    float x;
    float y;
    float f14;
    float f18;
    float pos[3];
    float f28[3];
    u8 pad34[0x68 - 0x34];
} Wheel; /* 0x68 bytes */

typedef struct {
    u8 pad0[0x3C];
    s32 angle[3];
    u8 pad48[0x54 - 0x48];
    s32 unk54;
    u8 pad58[0x6C - 0x58];
    float frontZ;
    float frontY;
    u8 pad74[0x78 - 0x74];
    float rearZ;
    float rearY;
} Body;

typedef struct {
    u32 flags;
    u8 pad4[4];
    s32 id;
    u8 padC[4];
    Body *body;
    void (*callback)(void);
    u8 pad18[0x20 - 0x18];
    float unk20;
    float throttle;
    float unk28;
    s32 gear;
    u8 pad30[0x34 - 0x30];
    s32 surface;
    u8 pad38[0x6C - 0x38];
    Params *params;
    float pos[3];
    float vel[3];
    float accel[3];
    float angle[3];
    float angvel[3];
    u8 padAC[0xC8 - 0xAC];
    s32 unkC8;
    s32 unkCC;
    u8 padD0[0xD4 - 0xD0];
    float unkD4;
    float rpm;
    float unkDC;
    u8 padE0[0xE4 - 0xE0];
    float unkE4;
    float unkE8;
    float unkEC;
    float unkF0;
    float unkF4;
    s32 unkF8;
    float grip[2];
    s32 unk104;
    u8 pad108[0x110 - 0x108];
    float unk110;
    float unk114;
    Wheel wheel[4];
    u8 pad2B8[0x2D4 - 0x2B8];
    float unk2D4;
    float unk2D8;
} Racer;

typedef struct {
    s32 flags;
    u8 pad4[0xC];
} SurfaceInfo;

typedef struct {
    float x, y, z;
} Vec3f;

extern s32 func_80010E04(Racer *);
extern s32 func_80017F10(s32, Racer *, s32);
extern void func_80018848(Racer *, Body *);
extern void func_8001A3CC(Racer *);
extern void func_8001A998(Racer *, s32, s32);
extern s32 func_8002837C(float *);
extern void func_8003D0A0(Wheel *);
extern void func_8003D9B4(Wheel *);
extern float func_8003DA6C(float, float, s32 *, s32 *, s32 *, s32 *);
extern void func_80040A78(Racer *);
extern float func_800421A8(s32, float *);
extern s32 func_80042868(float, float);
extern float func_80042A30(float);
extern void func_80042E70(s32 *, float *, Mtx34 *, Mtx34 *);
extern float func_80046888(void);
extern Vec3f *func_8004C190(s32, Mtx34 *);
extern float sqrtf(float);
extern void func_8001D390(void);

extern float D_8006D188;
extern float D_8006EDC0[];
extern Mtx34 *D_8007F8C8;
extern Mtx34 *D_8007F8CC;
extern Mtx34 **D_8007F8D0;
extern Mtx34 **D_8007F8D4;
extern s32 D_800873F0[];
extern float D_8008742C[];
extern float D_80087440[];
extern s32 D_800874D0[];
extern float D_8008754C;
extern float D_800881F0;
extern float D_800881F4;
extern float D_800881F8;
extern float D_800881FC;
extern float D_80088200;
extern float D_80088208;
extern s32 D_8009047C;
extern Wheel *D_800920C4;
extern float D_80094964;
extern s32 D_80094B48;
extern Params *D_80095994;
extern s32 D_80096A9C;
extern float D_800970D8;
extern Mtx34 *D_800CF61C;
extern Vec3f D_801000F0;
extern float D_80100108;
extern float D_801001F0;
extern Wheel *D_80101D64;
extern float D_80101D68;
extern s32 D_801033E4;
extern Mtx34 *D_801038A8;
extern SurfaceInfo *D_80103AFC;
extern s32 D_80105D94;
extern float D_80105EA8;
extern s32 D_80105FFC;
extern float D_80106724;
extern s32 D_8012C258;
extern s32 D_8012C2D8;
extern Body *D_8015E630;

/* Rebuild the body angles and orientation matrices from the racer state. */
static __inline__ void UpdateOrientation(Racer *r)
{
    D_8015E630->angle[0] = func_8002837C(&r->angle[0]);
    D_8015E630->angle[1] = func_8002837C(&r->angle[1]);
    D_8015E630->angle[2] = func_8002837C(&r->angle[2]);
    r->unkF8 = func_80042868(r->vel[0], r->vel[2]);
    func_80042E70(D_8015E630->angle, r->pos, D_801038A8, D_800CF61C);
    D_8007F8D0[r->id] = D_801038A8;
    D_8007F8D4[r->id] = D_800CF61C;
}

/* Racer physics: D_80105FFC sub-steps of engine, wheel spin, suspension,
   integration, orientation and ground contact. */
void func_8002601C(Racer *r)
{
    s32 hit;
    s32 k;
    s32 count;
    float a;
    float b;
    float d;
    float e;
    float g;
    float h;
    float u;
    float v;
    float w;
    Vec3f *p;

    count = D_80105FFC;
    D_80095994 = r->params;
    D_8015E630 = r->body;
    D_801038A8 = &D_8007F8C8[r->id];
    D_800CF61C = &D_8007F8CC[r->id];
    for (; count > 0; count--) {
        D_80088208 = r->angle[0];
        D_80105D94 = D_800873F0[r->unkCC & 3];
        D_80096A9C = D_800873F0[(r->unkCC >> 2) & 3];
        D_8012C258 = D_80105D94 + D_80096A9C;
        D_8009047C = D_800873F0[r->unkC8 & 3];
        D_8012C2D8 = D_800873F0[(r->unkC8 >> 2) & 3];
        r->unk114 = D_80095994->f54 * r->unk20;
        D_80094B48 = D_8009047C + D_8012C2D8;
        if (D_80094B48 != 0) {
            D_80101D68 = D_8006EDC0[D_80094B48];
            D_80106724 = D_8006EDC0[D_8009047C];
            D_800970D8 = D_8006EDC0[D_8012C2D8];
        } else {
            D_80101D68 = D_8008754C;
            D_80106724 = D_8008754C;
            D_800970D8 = D_8008754C;
        }
        if (r->unk28 >= 0.05f) {
            a = r->unk28 * r->unk28;
            a *= r->unk28;
            D_800881FC = a * 5500.0f;
            D_80088200 = D_800881FC;
        } else {
            D_800881FC = 0.0f;
            D_80088200 = 0.0f;
        }
        D_800920C4 = &r->wheel[2];
        if (r->gear > 0) {
            D_800881F8 = r->unkE8 * func_80042A30(D_800920C4->f14) * 572.95776f;
            D_800881F8 *= D_80095994->gear[r->gear].ratio * r->unk2D4;
            if (D_800881F8 < 0.0f) {
                D_800881F8 = -D_800881F8;
            }
        } else if (r->gear == -1) {
            D_800881F8 = r->unkE8 * func_80042A30(D_800920C4->f14) * 572.95776f;
            D_800881F8 *= D_80095994->gear[1].ratio * -1.5f * r->unk2D4;
            if (D_800881F8 < 0.0f) {
                D_800881F8 = -D_800881F8;
            }
        } else {
            D_800881F8 = r->throttle * 8000.0f;
        }
        a = r->throttle * 8000.0f;
        r->unkD4 = r->unkD4 * 0.75f + D_800881F8 * 0.25f;
        D_800881F8 = r->unkD4;
        d = a - D_800881F8;
        if (r->gear == 1) {
            if ((D_800881F8 < 2500.0f) & (d > 0.0f)) {
                if (d < 2000.0f) {
                    d = a;
                } else {
                    d = D_800881F8 + 2000.0f;
                }
            } else if ((D_800881F8 < 4500.0f) & (d > 0.0f)) {
                if (D_800881F8 + d < 4500.0f) {
                    d = a;
                } else {
                    d = 4500.0f;
                }
            } else {
                d = D_800881F8;
            }
            if (d > 8000.0f) {
                d = 8000.0f;
            }
        } else {
            d = D_800881F8;
            if (d < 750.0f) {
                d = 750.0f;
            }
        }
        g = d * 0.002f;
        k = g;
        d = g - k;
        if (r->gear > 0) {
            e = D_80087440[k] * (1.0f - d) + D_80087440[k + 1] * d;
            r->flags &= ~0x400;
            D_800881F0 = D_80095994->f90 * e;
            if (r->throttle < 0.05f) {
                D_800881F0 *= 0.0f;
            }
            a = D_8008742C[r->gear] * D_80095994->gear[r->gear].ratio;
            D_800881F4 = r->unk2D8 * D_800881F0 * a;
            if (r->flags & 0x2000) {
                D_800881F8 = 750.0f;
                r->rpm -= 1000.0f;
            }
        } else {
            D_800881F4 = 0.0f;
        }
        if (D_800920C4->flags & 0x10) {
            if (D_8012C2D8 != 0) {
                D_800881F8 = 100.0f;
            } else {
                D_800881F8 = 200.0f;
            }
        } else if (D_800920C4->flags & 0x20) {
            if (D_8012C2D8 != 0) {
                D_800881F8 = -100.0f;
            } else {
                D_800881F8 = -200.0f;
            }
        } else {
            if (D_800881F8 < 750.0f) {
                D_800881F8 = r->throttle * 8000.0f;
            }
            D_800881F8 = (D_800881F8 - r->rpm) * 0.125f;
        }
        r->rpm += D_800881F8;
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < D_8006D188) {
            r->rpm = D_8006D188;
        }
        r->unkDC *= 0.4f;
        if (r->vel[1] < 0.0f && r->unk104 >= 5 && r->vel[1] < -273.77777f) {
            r->vel[1] = -273.77777f;
        }
        if (r->flags & 0x1000) {
            r->flags &= ~0x1000;
        }

        D_800920C4 = &r->wheel[0];
        D_80101D64 = &r->wheel[1];
        D_800920C4->flags &= ~0x3C;
        D_80101D64->flags &= ~0x3C;
        if (r->grip[0] >= 0.95f) {
            r->grip[0] = 1.0f;
        } else {
            r->grip[0] = r->grip[0] * 0.98f + (1.0f - 0.98f);
            if (r->grip[0] > 1.0f) {
                r->grip[0] = 1.0f;
            }
        }
        D_800920C4->spin *= 0.98f;
        D_80101D64->spin *= 0.98f;
        b = (D_800920C4->spin + D_80101D64->spin) * 0.5f;
        a = D_800881FC * D_80095994->f20 * 0.5f;
        if (b < 0.0f) {
            a = -a;
        } else if (b == 0.0f) {
            a = 0.0f;
        }
        if (a < 0.0f) {
            if (a < b) {
                a = b;
            }
        } else if (a > 0.0f) {
            if (b < a) {
                a = b;
            }
        }
        D_800920C4->spin -= a * 0.3f;
        D_80101D64->spin = D_800920C4->spin;

        D_800920C4 = &r->wheel[2];
        D_80101D64 = &r->wheel[3];
        D_800920C4->flags &= ~0x3C;
        D_80101D64->flags &= ~0x3C;
        if (r->grip[1] >= 0.95f) {
            r->grip[1] = 1.0f;
        } else {
            r->grip[1] = r->grip[1] * 0.98f + (1.0f - 0.98f);
            if (r->grip[1] > 1.0f) {
                r->grip[1] = 1.0f;
            }
        }
        D_800920C4->spin *= 0.98f;
        D_80101D64->spin *= 0.98f;
        if (D_800881F4 >= D_80088200) {
            if (D_800881F4 > 0.0f) {
                D_800920C4->flags |= 0x10;
                D_80101D64->flags |= 0x10;
            }
            a = (D_800881F4 - D_80088200) * D_80095994->f2C * 0.5f;
        } else {
            D_800920C4->flags |= 0x20;
            D_80101D64->flags |= 0x20;
            b = (D_800920C4->spin + D_80101D64->spin) * 0.5f;
            a = (D_80088200 - D_800881F4) * D_80095994->f2C * 0.5f;
            if (b < 0.0f) {
                a = -a;
            } else if (b == 0.0f) {
                a = 0.0f;
            }
            if (a < 0.0f) {
                if (a < b) {
                    a = b;
                }
            } else if (a > 0.0f) {
                if (b < a) {
                    a = b;
                }
            }
            a = -a;
        }
        D_800920C4->spin += a * 0.3f;
        D_80101D64->spin = D_800920C4->spin;

        r->accel[0] = 0.0f;
        r->accel[1] = -0.82500005f;
        r->accel[2] = 0.0f;
        r->vel[0] += D_80105EA8 * r->accel[0];
        r->vel[1] += D_80105EA8 * r->accel[1];
        r->vel[2] += D_80105EA8 * r->accel[2];
        a = r->angvel[0];
        d = r->angvel[2];
        w = r->vel[0] * D_800CF61C->m[1][0] + r->vel[1] * D_800CF61C->m[1][1] + r->vel[2] * D_800CF61C->m[1][2];

        D_800920C4 = &r->wheel[0];
        D_800920C4->flags &= ~2;
        if (!(D_800920C4->flags & 0x80000000)) {
            D_80094964 = D_800920C4->len * D_80095994->f94;
            D_80094964 = D_80094964 * func_80042A30(D_80095994->f18) - D_800CF61C->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= D_80095994->f98;
            } else {
                D_80094964 *= D_80095994->f9C;
            }
            D_800920C4->f18 += D_80094964;
        }
        D_80094964 = a * D_8015E630->frontZ - d * D_800920C4->x + w;
        h = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * h;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_800920C4->len > D_80095994->f08) {
            D_800920C4->len = D_80095994->f08;
            if (D_800920C4->f18 > 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
        }
        D_800920C4->y = D_80095994->f00 - D_800920C4->len;

        D_800920C4 = &r->wheel[1];
        D_800920C4->flags &= ~2;
        if (!(D_800920C4->flags & 0x80000000)) {
            D_80094964 = D_800920C4->len * D_80095994->f94;
            D_80094964 = D_80094964 * func_80042A30(D_80095994->f18) - D_800CF61C->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= D_80095994->f98;
            } else {
                D_80094964 *= D_80095994->f9C;
            }
            D_800920C4->f18 += D_80094964;
        }
        D_80094964 = a * D_8015E630->frontZ - d * D_800920C4->x + w;
        h = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * h;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_800920C4->len > D_80095994->f08) {
            D_800920C4->len = D_80095994->f08;
            if (D_800920C4->f18 > 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
        }
        D_800920C4->y = D_80095994->f00 - D_800920C4->len;

        D_800920C4 = &r->wheel[2];
        D_800920C4->flags &= ~2;
        if (!(D_800920C4->flags & 0x80000000)) {
            D_80094964 = D_800920C4->len * D_80095994->fA0;
            D_80094964 = D_80094964 * func_80042A30(D_80095994->f24) - D_800CF61C->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= D_80095994->fA4;
            } else {
                D_80094964 *= D_80095994->fA8;
            }
            D_800920C4->f18 += D_80094964;
        }
        D_80094964 = a * D_8015E630->rearZ - d * D_800920C4->x + w;
        h = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * h;
        if (D_800920C4->len < D_80095994->f10) {
            D_800920C4->len = D_80095994->f10;
            if (D_800920C4->flags & 0x80000000) {
                if (D_800920C4->f18 < 0.0f) {
                    D_800920C4->f18 = 0.0f;
                }
                if (D_80094964 < -3.911111f) {
                    D_800920C4->flags |= 2;
                }
            }
        }
        if (D_800920C4->len > D_80095994->f14) {
            D_800920C4->len = D_80095994->f14;
            if (D_800920C4->f18 > 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
        }
        D_800920C4->y = D_80095994->f0C - D_800920C4->len;

        D_800920C4 = &r->wheel[3];
        D_800920C4->flags &= ~2;
        if (!(D_800920C4->flags & 0x80000000)) {
            D_80094964 = D_800920C4->len * D_80095994->fA0;
            D_80094964 = D_80094964 * func_80042A30(D_80095994->f24) - D_800CF61C->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= D_80095994->fA4;
            } else {
                D_80094964 *= D_80095994->fA8;
            }
            D_800920C4->f18 += D_80094964;
        }
        D_80094964 = a * D_8015E630->rearZ - d * D_800920C4->x + w;
        h = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * h;
        if (D_800920C4->len < D_80095994->f10) {
            D_800920C4->len = D_80095994->f10;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_800920C4->len > D_80095994->f14) {
            D_800920C4->len = D_80095994->f14;
            if (D_800920C4->f18 > 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
        }
        D_800920C4->y = D_80095994->f0C - D_800920C4->len;

        r->angle[0] += D_80105EA8 * r->angvel[0] * 2.1474836e9f * 0.31830987f;
        r->angle[1] += D_80105EA8 * r->angvel[1] * 2.1474836e9f * 0.31830987f;
        r->angle[2] += D_80105EA8 * r->angvel[2] * 2.1474836e9f * 0.31830987f;
        if (r->angle[0] < -2.1474836e9f) {
            r->angle[0] += 4294967296.0f;
        }
        if (r->angle[0] >= 2.1474836e9f) {
            r->angle[0] -= 4294967296.0f;
        }
        if (r->angle[1] < -2.1474836e9f) {
            r->angle[1] += 4294967296.0f;
        }
        if (r->angle[1] >= 2.1474836e9f) {
            r->angle[1] -= 4294967296.0f;
        }
        if (r->angle[2] < -2.1474836e9f) {
            r->angle[2] += 4294967296.0f;
        }
        if (r->angle[2] >= 2.1474836e9f) {
            r->angle[2] -= 4294967296.0f;
        }
        UpdateOrientation(r);
        D_80088208 = r->angle[0] - D_80088208;
        if (D_80088208 < 0.0f && D_80088208 < -2.1474836e9f) {
            D_80088208 += 4294967296.0f;
        }
        if (D_80088208 > 0.0f && D_80088208 > 2.1474836e9f) {
            D_80088208 -= 4294967296.0f;
        }
        D_80088208 *= 8.381903e-8f;
        r->unk110 += D_80088208 < 0.0f ? -D_80088208 : D_80088208;
        if (r->unk110 > 315.0f) {
            r->angvel[0] *= 0.95f;
            r->angvel[2] *= 0.95f;
        }
        if (r->unk110 > 337.5f) {
        crash:
            r->flags &= ~0x20;
            r->unk110 = 0.0f;
            r->callback = func_8001D390;
            if (r->flags & 2) {
                func_8001A3CC(r);
            }
            break;
        }
        if (func_80010E04(r) != 0) {
            UpdateOrientation(r);
        }

        D_800920C4 = &r->wheel[0];
        D_80101D64 = &r->wheel[1];
        b = D_801038A8->m[0][2] * D_8015E630->frontZ + r->pos[0];
        D_800920C4->pos[0] = D_801038A8->m[0][0] * D_800920C4->x + D_801038A8->m[0][1] * (D_800920C4->y - D_8015E630->frontY) + b;
        D_80101D64->pos[0] = D_801038A8->m[0][0] * D_80101D64->x + D_801038A8->m[0][1] * (D_80101D64->y - D_8015E630->frontY) + b;
        b = D_801038A8->m[1][2] * D_8015E630->frontZ + r->pos[1];
        D_800920C4->pos[1] = D_801038A8->m[1][0] * D_800920C4->x + D_801038A8->m[1][1] * (D_800920C4->y - D_8015E630->frontY) + b;
        D_80101D64->pos[1] = D_801038A8->m[1][0] * D_80101D64->x + D_801038A8->m[1][1] * (D_80101D64->y - D_8015E630->frontY) + b;
        b = D_801038A8->m[2][2] * D_8015E630->frontZ + r->pos[2];
        D_800920C4->pos[2] = D_801038A8->m[2][0] * D_800920C4->x + D_801038A8->m[2][1] * (D_800920C4->y - D_8015E630->frontY) + b;
        D_80101D64->pos[2] = D_801038A8->m[2][0] * D_80101D64->x + D_801038A8->m[2][1] * (D_80101D64->y - D_8015E630->frontY) + b;
        D_800920C4 = &r->wheel[2];
        D_80101D64 = &r->wheel[3];
        b = D_801038A8->m[0][2] * D_8015E630->rearZ + r->pos[0];
        D_800920C4->pos[0] = D_801038A8->m[0][0] * D_800920C4->x + D_801038A8->m[0][1] * (D_800920C4->y - D_8015E630->rearY) + b;
        D_80101D64->pos[0] = D_801038A8->m[0][0] * D_80101D64->x + D_801038A8->m[0][1] * (D_80101D64->y - D_8015E630->rearY) + b;
        b = D_801038A8->m[1][2] * D_8015E630->rearZ + r->pos[1];
        D_800920C4->pos[1] = D_801038A8->m[1][0] * D_800920C4->x + D_801038A8->m[1][1] * (D_800920C4->y - D_8015E630->rearY) + b;
        D_80101D64->pos[1] = D_801038A8->m[1][0] * D_80101D64->x + D_801038A8->m[1][1] * (D_80101D64->y - D_8015E630->rearY) + b;
        b = D_801038A8->m[2][2] * D_8015E630->rearZ + r->pos[2];
        D_800920C4->pos[2] = D_801038A8->m[2][0] * D_800920C4->x + D_801038A8->m[2][1] * (D_800920C4->y - D_8015E630->rearY) + b;
        D_80101D64->pos[2] = D_801038A8->m[2][0] * D_80101D64->x + D_801038A8->m[2][1] * (D_80101D64->y - D_8015E630->rearY) + b;
        if (!(count & 1)) {
            if (r->flags & 0x02000000) {
                func_80040A78(r);
            }
            func_8003D0A0(&r->wheel[0]);
        } else {
            func_8003D9B4(&r->wheel[0]);
        }

        if (r->vel[1] < 0.0f) {
            D_800920C4 = &r->wheel[0];
            D_80101D64 = &r->wheel[1];
            D_801000F0.x = D_800920C4->f28[0] + D_80101D64->f28[0];
            D_801000F0.y = D_800920C4->f28[1] + D_80101D64->f28[1];
            D_801000F0.z = D_800920C4->f28[2] + D_80101D64->f28[2];
            D_800920C4 = &r->wheel[2];
            D_80101D64 = &r->wheel[3];
            D_801000F0.x += D_800920C4->f28[0] + D_80101D64->f28[0];
            D_801000F0.y += D_800920C4->f28[1] + D_80101D64->f28[1];
            D_801000F0.z += D_800920C4->f28[2] + D_80101D64->f28[2];
            D_801000F0.x *= 0.25f;
            D_801000F0.y *= 0.25f;
            D_801000F0.z *= 0.25f;
            p = func_8004C190(D_8015E630->unk54, D_801038A8);
            w = p->y + r->pos[1];
            hit = 0;
            k = -1;
            if (w < func_8003DA6C(p->x + r->pos[0], p->z + r->pos[2], &r->surface, &D_801033E4, &hit, &k)) {
                if (r->vel[1] < 0.0f) {
                    a = -r->vel[1] * 0.09625668f;
                    k = a + func_80046888() + 2.0f;
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                } else {
                    k = 0;
                }
                func_80017F10(D_800874D0[k], r, 0xFF);
                if (D_801000F0.x * D_801038A8->m[0][1] + D_801000F0.y * D_801038A8->m[1][1] + D_801000F0.z * D_801038A8->m[2][1] > 0.0f) {
                    goto crash;
                }
                if (!(D_80103AFC[r->surface].flags & 2)) {
                    r->vel[1] = 24.750002f;
                } else {
                    r->vel[1] = 16.5f;
                }
                r->vel[0] = 0.0f;
                r->vel[2] = 0.0f;
                func_8001A998(r, 1, 1);
                r->unk104 = 0;
            }
        }

        r->unk104++;
        D_800920C4 = &r->wheel[0];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_800920C4 = &r->wheel[1];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_800920C4 = &r->wheel[2];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_800920C4 = &r->wheel[3];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        r->unkCC = r->unkC8;
        r->unkC8 = 0;
        r->unkE8 = r->vel[0] * D_800CF61C->m[2][0] + r->vel[1] * D_800CF61C->m[2][1] + r->vel[2] * D_800CF61C->m[2][2];
        r->unkEC = r->vel[0] * D_800CF61C->m[0][0] + r->vel[1] * D_800CF61C->m[0][1] + r->vel[2] * D_800CF61C->m[0][2];
        D_80100108 = func_800421A8(r->unkF8, &D_801001F0);
        r->unkF0 = r->vel[0] * D_80100108 + r->vel[2] * D_801001F0;
        if (r->gear != 0) {
            r->unkF4 = r->rpm * func_80042A30(D_80095994->gear[r->gear].ratio * r->unk2D4) * 0.0017453294f * r->wheel[2].f14;
        } else {
            r->unkF4 = sqrtf(r->vel[0] * r->vel[0] + r->vel[2] * r->vel[2]);
        }
        r->unkE4 *= 0.67f;
    }
    func_80018848(r, D_8015E630);
}
