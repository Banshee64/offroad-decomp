/* Parked draft (2026-10-22, pass 30): first semantic draft of the player
 * racer physics step (35,980 bytes, 8,994 lines). kscore 3,120 raw, 765 with
 * registers masked; compiles to 35,592 bytes (retail 35,980).
 * Built from m2c (jump table D_80087510 supplied as jtbl rodata) and the
 * sibling drafts 8001ADA4/8002601C (same Racer/Wheel/Params/Body types).
 * Known:
 * - Per-section float temporaries (a4, b4, ... one set per commented
 *   section): one set of function-wide floats crossed calls everywhere,
 *   took f20-f30 and pushed the hoisted 0.0f into a GPR (masked 1,226 ->
 *   753); retail keeps 0.0f in f30, 1.0f/0.5f in s3/s4 and spills boost
 *   (sp+20) and the sub-step count (sp+28, reused for the skid flags).
 * - The contact switch bodies are in source order general (6,7,9,11,13,14,
 *   15), 3, 12, 5, 10, 1, 2, 4, 8 (from the jump table); its `g` keeps the
 *   last wheel's ground height when no case runs (tested afterwards).
 * - Grip blocks test `e + f < h` first (no-slide path laid out first); the
 *   rear slide flags are 4 / (e*1.5<=f ? 0x18|8) / 4 + (0x18|8).
 * - Each wheel's surface index is read into a local (n) at the top of its
 *   contact block: retail computes surface * 12 once and reloads
 *   D_80095994->f5C per table term (3,300 -> 3,120 raw).
 * - The landing block tests unk104 >= 11 first; the sound defaults to 0x3CF
 *   before `if (n < 2)`; D_80087338 is s8 (lb).
 * - Engine torque: the table interpolation times the gear ratio is computed
 *   before D_800881C0 = 0 and the 0x400 tests, then e *= 100/10 in place.
 * - func_8001A4CC(r, 1) and func_800183E4(r) take the racer only (m2c's
 *   float arguments were leftover f12 values); func_8005D190 is the sqrtf
 *   fallback of the inline sqrt.s.
 * Left: scheduling/allocation throughout (load order in the weight-transfer
 *   and four-wheel load blocks, the 0.1815/-0.2541 steering clamp that
 *   retail cross-jumps after loading the limit into one register, the
 *   (s32)(float)body->unkE8 argument), the frame (retail 224 bytes,
 *   saving s0-s8 with &D_800881A4 hoisted into s8; here 208), and the per-section variable split
 *   is approximate. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    float m[3][4];
} Mtx34;

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float f00;
    float f04;
    float f08;
    float f0C;
    float f10;
    float f14;
    float f18;
    float f1C;
    float f20;
    float f24;
    float f28;
    float f2C;
    float f30;
    float f34;
    float f38;
    float f3C;
    float f40;
    float f44;
    float f48;
    float f4C;
    float f50;
    float f54;
    float f58;
    float f5C;
    float f60;
    float f64;
    float f68;
    float f6C;
    float f70;
    float f74;
    float f78;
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
    float normal[3];
    u8 pad34[0x40 - 0x34];
    float ground;
    u8 pad44[0x48 - 0x44];
    s32 surface;
    u32 surfaceFlags;
    u8 pad50[0x68 - 0x50];
} Wheel; /* 0x68 bytes */

typedef struct {
    u8 pad0[0x14];
    s32 unk14;
    u8 pad18[0x3C - 0x18];
    s32 angle[3];
    u8 pad48[0x6C - 0x48];
    float frontZ;
    float frontY;
    u8 pad74[0x78 - 0x74];
    float rearZ;
    float rearY;
    float unk80;
    u8 pad84[0x94 - 0x84];
    float unk94;
    u8 pad98[0xA8 - 0x98];
    float unkA8;
    u8 padAC[0xBC - 0xAC];
    float unkBC;
    u8 padC0[0xE0 - 0xC0];
    s32 unkE0;
    u8 padE4[0xE8 - 0xE4];
    s32 unkE8;
} Body;

typedef struct {
    u32 flags;
    u8 pad4[4];
    s32 id;
    u8 padC[4];
    Body *body;
    u8 pad14[0x20 - 0x14];
    float unk20;
    float throttle;
    float unk28;
    s32 gear;
    u8 pad30[0x3C - 0x30];
    s32 unk3C;
    s32 unk40;
    u8 pad44[0x6C - 0x44];
    Params *params;
    float pos[3];
    float vel[3];
    float accel[3];
    float angle[3];
    float angvel[3];
    float angaccel[3];
    float unkB8;
    float unkBC;
    float unkC0;
    float unkC4;
    s32 unkC8;
    s32 unkCC;
    s32 unkD0;
    float unkD4;
    float rpm;
    float unkDC;
    float unkE0;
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
    u8 pad2B8[0x2BC - 0x2B8];
    s32 unk2BC;
    u8 pad2C0[0x2C4 - 0x2C0];
    s32 unk2C4;
    u8 pad2C8[0x2CC - 0x2C8];
    float unk2CC;
    float unk2D0;
    float unk2D4;
    float unk2D8;
    float unk2DC;
    u8 pad2E0[0x2E4 - 0x2E0];
    float unk2E4;
} Racer;

typedef struct {
    u8 pad0[0x3C];
    s32 *height;
} Track;

extern s32 func_80010C1C(Racer *);
extern s32 func_80010E04(Racer *);
extern s32 func_80017F10(s32, Racer *, s32);
extern void func_800183E4(Racer *);
extern void func_80018848(Racer *, Body *);
extern void func_80019FBC(Racer *);
extern float func_8001A170(Racer *);
extern float func_8001A1DC(Racer *);
extern float func_8001A250(Racer *);
extern void func_8001A3CC(Racer *);
extern void func_8001A4CC(Racer *, s32);
extern s32 func_8002837C(float *);
extern void func_8003BAE8(Racer *, s32, s32);
extern void func_8003BC50(Racer *, s32);
extern void func_8003D0A0(Wheel *);
extern void func_8003D9B4(Wheel *);
extern void func_80040990(Racer *);
extern float func_800421A8(s32, float *);
extern float func_800422D8(s32);
extern float func_8004239C(s32, float *);
extern s32 func_80042868(float, float);
extern float func_80042A30(float);
extern void func_80042E70(s32 *, float *, Mtx34 *, Mtx34 *);
extern void func_800433A4(s32 *, Mtx34 *);
extern s32 func_80046814(s32);
extern float func_80046888(void);
extern void func_80046AD4(Racer *, s32);
extern float sqrtf(float);

extern float D_8006D188;
extern float D_8006E650;
extern float D_8006EDC0[];
extern Mtx34 *D_8007F8A8;
extern Mtx34 *D_8007F8C8;
extern Mtx34 *D_8007F8CC;
extern Mtx34 **D_8007F8D0;
extern Mtx34 **D_8007F8D4;
extern s32 D_8007F95C;
extern Vec3f D_80087290[];
extern s8 D_80087338[];
extern Vec3f D_80087348[];
extern s32 D_800873F0[];
extern float D_8008742C[];
extern float D_80087440[];
extern float D_80087488[];
extern s32 D_800874D0[];
extern s32 D_800874F0;
extern s32 D_800874F4[];
extern float D_8008750C;
extern float D_80088168;
extern float D_80088170;
extern float D_80088174;
extern float D_80088178;
extern float D_8008817C;
extern float D_80088180;
extern float D_80088184;
extern float D_80088188;
extern float D_80088190;
extern float D_80088194;
extern float D_80088198;
extern float D_800881A0;
extern Vec3f D_800881A4;
extern Vec3f D_800881B0;
extern float D_800881BC;
extern float D_800881C0;
extern float D_800881C4;
extern float D_800881C8;
extern float D_800881CC;
extern float D_800881D0;
extern float D_800881D4;
extern float D_800881D8;
extern float D_800881DC;
extern float D_800881E0;
extern float D_800881E4;
extern float D_800881E8;
extern float D_800881EC;
extern float D_800903B8;
extern Vec3f D_800903FC;
extern Vec3f *D_8009040C;
extern s32 D_8009047C;
extern Wheel *D_800920C4;
extern s32 D_800928D4[3];
extern float D_80094964;
extern s32 D_80094B48;
extern Vec3f *D_80095780;
extern Params *D_80095994;
extern s32 D_8009599C;
extern float D_800959A4;
extern float D_80096328;
extern float D_80096A3C;
extern s32 D_80096A9C;
extern Vec3f D_80097090;
extern float D_8009709C;
extern float D_800970A0;
extern float D_800970D8;
extern float D_800970DC;
extern float D_8009712C;
extern Mtx34 *D_800CF61C;
extern Vec3f D_801000F0;
extern float D_80100108;
extern float D_80100120;
extern float D_801001F0;
extern Wheel *D_80101D64;
extern float D_80101D68;
extern float D_80101F80;
extern float D_801021B0;
extern float D_801021B4;
extern float D_80103330;
extern float D_8010336C;
extern Vec3f D_801033E4;
extern Mtx34 *D_801038A8;
extern Track *D_801038B0;
extern float D_80103BB4;
extern Vec3f D_80105D88;
extern s32 D_80105D94;
extern float D_80105EA8;
extern s32 D_80105FFC;
extern float D_80106004;
extern float D_80106724;
extern s32 D_8012C258;
extern s32 D_8012C2D8;
extern float D_8012C2DC;
extern float D_8012C488;
extern float D_8015E5BC;
extern float D_8015E5C4;
extern float D_8015E628;
extern Body *D_8015E630;
extern float D_8015E67C;
extern float D_8015E680;
extern float D_8015E684;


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

/* World positions of the four wheel contact points. */
static __inline__ void UpdateWheelPositions(Racer *r)
{
    float t;

    D_800920C4 = &r->wheel[0];
    D_80101D64 = &r->wheel[1];
    t = D_801038A8->m[0][2] * D_8015E630->frontZ + r->pos[0];
    D_800920C4->pos[0] = D_801038A8->m[0][0] * D_800920C4->x + D_801038A8->m[0][1] * (D_800920C4->y - D_8015E630->frontY) + t;
    D_80101D64->pos[0] = D_801038A8->m[0][0] * D_80101D64->x + D_801038A8->m[0][1] * (D_80101D64->y - D_8015E630->frontY) + t;
    t = D_801038A8->m[1][2] * D_8015E630->frontZ + r->pos[1];
    D_800920C4->pos[1] = D_801038A8->m[1][0] * D_800920C4->x + D_801038A8->m[1][1] * (D_800920C4->y - D_8015E630->frontY) + t;
    D_80101D64->pos[1] = D_801038A8->m[1][0] * D_80101D64->x + D_801038A8->m[1][1] * (D_80101D64->y - D_8015E630->frontY) + t;
    t = D_801038A8->m[2][2] * D_8015E630->frontZ + r->pos[2];
    D_800920C4->pos[2] = D_801038A8->m[2][0] * D_800920C4->x + D_801038A8->m[2][1] * (D_800920C4->y - D_8015E630->frontY) + t;
    D_80101D64->pos[2] = D_801038A8->m[2][0] * D_80101D64->x + D_801038A8->m[2][1] * (D_80101D64->y - D_8015E630->frontY) + t;
    D_800920C4 = &r->wheel[2];
    D_80101D64 = &r->wheel[3];
    t = D_801038A8->m[0][2] * D_8015E630->rearZ + r->pos[0];
    D_800920C4->pos[0] = D_801038A8->m[0][0] * D_800920C4->x + D_801038A8->m[0][1] * (D_800920C4->y - D_8015E630->rearY) + t;
    D_80101D64->pos[0] = D_801038A8->m[0][0] * D_80101D64->x + D_801038A8->m[0][1] * (D_80101D64->y - D_8015E630->rearY) + t;
    t = D_801038A8->m[1][2] * D_8015E630->rearZ + r->pos[1];
    D_800920C4->pos[1] = D_801038A8->m[1][0] * D_800920C4->x + D_801038A8->m[1][1] * (D_800920C4->y - D_8015E630->rearY) + t;
    D_80101D64->pos[1] = D_801038A8->m[1][0] * D_80101D64->x + D_801038A8->m[1][1] * (D_80101D64->y - D_8015E630->rearY) + t;
    t = D_801038A8->m[2][2] * D_8015E630->rearZ + r->pos[2];
    D_800920C4->pos[2] = D_801038A8->m[2][0] * D_800920C4->x + D_801038A8->m[2][1] * (D_800920C4->y - D_8015E630->rearY) + t;
    D_80101D64->pos[2] = D_801038A8->m[2][0] * D_80101D64->x + D_801038A8->m[2][1] * (D_80101D64->y - D_8015E630->rearY) + t;
}

/* Player racer physics: D_80105FFC sub-steps of engine, steering, axle
   loads, tyre friction, suspension, integration and ground contact. */
void func_8001D390(Racer *r)
{
    float boost;
    s32 count;
    s32 k;
    s32 k2;
    s32 n;
    float a0;
    float b0;
    float d0;
    float e0;
    float g0;
    float b1;
    float c1;
    float d1;
    float e1;
    float f1;
    float g1;
    float a2;
    float b2;
    float b3;
    float c3;
    float a4;
    float b4;
    float c4;
    float d4;
    float e4;
    float f4;
    float g4;
    float h4;
    float u4;
    float a5;
    float b5;
    float c5;
    float d5;
    float e5;
    float f5;
    float g5;
    float h5;
    float a6;
    float b6;
    float c6;
    float a7;
    float b7;
    float a8;
    float a9;
    float c9;
    float w9;
    float a10;
    float b10;
    float a11;
    float b11;
    float e11;
    float g11;
    float h11;
    float u11;
    float a12;
    float b12;

    boost = r->unk2D0;
    if (r->unk2C4 > 0) {
        boost += r->unk2C4 * 0.02f;
        r->unk2C4--;
    }
    D_80095994 = r->params;
    D_8015E630 = r->body;
    D_801038A8 = &D_8007F8C8[r->id];
    D_800CF61C = &D_8007F8CC[r->id];
    if (r->flags & 0x10000000) {
        func_80019FBC(r);
    }
    for (count = D_80105FFC; count > 0; count--) {
        D_800881EC = r->angle[1];
        D_80105D94 = D_800873F0[r->unkCC & 3];
        D_80096A9C = D_800873F0[(r->unkCC >> 2) & 3];
        D_8012C258 = D_80105D94 + D_80096A9C;
        D_8009047C = D_800873F0[r->unkC8 & 3];
        D_8012C2D8 = D_800873F0[(r->unkC8 >> 2) & 3];
        r->unk114 = r->unk20 * 0.8f * D_80095994->f54;
        D_80094B48 = D_8009047C + D_8012C2D8;
        if (D_80094B48 != 0) {
            D_80101D68 = D_8006EDC0[D_80094B48];
            D_80106724 = D_8006EDC0[D_8009047C];
            D_800970D8 = D_8006EDC0[D_8012C2D8];
        } else {
            D_80101D68 = D_8008750C;
            D_80106724 = D_8008750C;
            D_800970D8 = D_8008750C;
        }
        if (r->unk28 >= 0.05f) {
            D_800881C8 = r->unk28 * r->unk28 * r->unk28 * 5500.0f;
            D_800881CC = D_800881C8;
        } else {
            D_800881C8 = 0.0f;
            D_800881CC = 0.0f;
        }
        D_800920C4 = &r->wheel[2];
        if (r->gear > 0) {
            D_800881C4 = r->unkE8 * func_80042A30(D_800920C4->f14) * 572.95776f;
            D_800881C4 *= D_80095994->gear[r->gear].ratio * r->unk2D4;
            if (D_800881C4 < 0.0f) {
                D_800881C4 = -D_800881C4;
            }
        } else if (r->gear == -1) {
            D_800881C4 = r->unkE8 * func_80042A30(D_800920C4->f14) * 572.95776f;
            D_800881C4 *= D_80095994->gear[1].ratio * -1.5f * r->unk2D4;
            if (D_800881C4 < 0.0f) {
                D_800881C4 = -D_800881C4;
            }
        } else {
            D_800881C4 = r->throttle * 8000.0f;
        }
        a0 = r->throttle * 8000.0f;
        r->unkD4 = r->unkD4 * 0.75f + D_800881C4 * 0.25f;
        D_800881C4 = r->unkD4;
        d0 = a0 - D_800881C4;
        if (r->gear == 1) {
            if ((D_800881C4 < 2500.0f) & (d0 > 0.0f)) {
                if (d0 < 2000.0f) {
                    d0 = a0;
                } else {
                    d0 = D_800881C4 + 2000.0f;
                }
            } else if ((D_800881C4 < 4500.0f) & (d0 > 0.0f)) {
                if (D_800881C4 + d0 < 4500.0f) {
                    d0 = a0;
                } else {
                    d0 = 4500.0f;
                }
            } else {
                d0 = D_800881C4;
            }
            if (d0 > 8000.0f) {
                d0 = 8000.0f;
            }
        } else {
            d0 = D_800881C4;
            if (d0 < 750.0f) {
                d0 = 750.0f;
            }
        }
        if (d0 > 8000.0f) {
            d0 = 8000.0f;
        }
        g0 = d0 * 0.002f;
        k = g0;
        d0 = g0 - k;
        if (r->gear > 0) {
            if ((r->unkC8 & 0xC) && (g0 = D_800881C4 - a0) > 0.0f) {
                e0 = (D_80087488[k] * (1.0f - d0) + D_80087488[k + 1] * d0) * D_80095994->gear[r->gear].ratio;
                D_800881C0 = 0.0f;
                if (D_80087488[k + 1] == 0.0f) {
                    r->flags &= ~0x400;
                }
                if (r->flags & 0x400) {
                    e0 *= 100.0f;
                } else {
                    e0 *= 10.0f;
                }
                if (g0 < 1000.0f) {
                    g0 *= 0.001f;
                    r->flags &= ~0x400;
                    e0 *= g0;
                }
                D_800881CC += e0;
            } else {
                r->flags &= ~0x400;
                D_800881BC = D_80095994->f90 * (D_80087440[k] * (1.0f - d0) + D_80087440[k + 1] * d0);
                if (r->throttle < 0.05f) {
                    D_800881BC *= 0.0f;
                }
                D_800881C0 = r->unk2D8 * D_800881BC * (D_8008742C[r->gear] * D_80095994->gear[r->gear].ratio);
                if (r->flags & 0x400000) {
                    D_800881C0 *= 1.33f;
                }
                if (r->flags & 0x2000) {
                    D_800881C4 = 750.0f;
                    r->rpm -= 1000.0f;
                }
                if (r->unk2C4 != 0) {
                    r->rpm += r->unk2C4 * 30;
                }
            }
        } else if (r->gear == -1) {
            D_800881BC = D_80095994->f90 * (D_80087440[k] * (1.0f - d0) + D_80087440[k + 1] * d0);
            if (r->throttle < 0.05f) {
                D_800881BC = 0.0f;
            }
            D_800881C0 = r->unk2D8 * -1.5f * D_80095994->gear[1].ratio * D_800881BC;
        } else {
            D_800881C0 = 0.0f;
        }
        if (D_800920C4->flags & 0x10) {
            if (D_8012C2D8 != 0) {
                D_800881C4 = 100.0f;
            } else {
                D_800881C4 = 200.0f;
            }
        } else if ((D_800920C4->flags & 0x20) && (D_800920C4->spin == 0.0f || D_8012C2D8 == 0)) {
            if (D_8012C2D8 != 0) {
                D_800881C4 = -100.0f;
            } else {
                D_800881C4 = -200.0f;
            }
        } else {
            if (D_800881C4 < 750.0f) {
                D_800881C4 = r->throttle * 8000.0f;
            }
            D_800881C4 = (D_800881C4 - r->rpm) * 0.125f;
        }
        r->rpm += D_800881C4;
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < D_8006D188) {
            r->rpm = D_8006D188;
        }
        if (r->flags & 0x10) {
            D_800881C0 = 0.0f;
        }
        D_800881E0 = r->unkE8 * 0.00175f * r->unkE8;
        if (r->unkE8 < 0.0f) {
            D_800881E0 = -D_800881E0;
        }
        if (r->unkC8 == 0) {
            D_800881E0 *= 0.5f;
        }
        D_800881E0 *= D_80095994->f58;
        D_800881DC = r->unkEC * 0.00175f * r->unkEC;
        if (r->unkEC < 0.0f) {
            D_800881DC = -D_800881DC;
        }
        D_800881A0 = r->unk114 * 1.4629181e-9f;
        if (D_8009047C != 0 && D_8012C2D8 != 0 && D_800881A0 != 0.0f) {
            D_800881D4 = -D_80095994->f40 * D_800881A0;
            D_800881D0 = func_80042A30(D_800881D4);
            b0 = r->unkE8;
            if (b0 < 0.0f) {
                b0 = -b0;
            }
            if (b0 > 273.77777f) {
                b0 = 273.77777f;
            }
            D_800881D8 = b0 * b0 * D_800881D4;
        } else {
            D_800881D4 = 0.0f;
            D_800881D8 = 0.0f;
            D_800881D0 = D_8008750C;
        }
        if (r->unkDC < D_800881D8) {
            r->unkDC = r->unkDC * 0.9f + D_800881D8 * 0.1f;
        } else {
            r->unkDC = r->unkDC * 0.4f + D_800881D8 * 0.6f;
        }

        /* Steering load split. */
        n = D_8015E630->angle[0];
        if (n < 0) {
            n = -n;
        }
        if (n <= 0x3FFFFFFF) {
            b1 = r->unkE0;
            D_80100108 = func_8004239C(D_8015E630->unkE0 * 0.75f, &D_801001F0);
            D_8015E5BC = -D_80095994->f64 * 1.1f;
            if (b1 > 0.55f) {
                b1 = 0.55f;
            } else if (b1 < -0.77f) {
                b1 = -0.77f;
            }
            c1 = r->unkF0 * 0.0036525426f;
            if (c1 > 1.0f) {
                c1 = 1.0f;
            }
            if (b1 > 0.18150002f) {
                e1 = 0.18150002f;
                b1 = ((r->unk2DC - 0.9f) * (c1 * 0.8f + 0.2f) + 1.0f) * (b1 - e1) + e1;
            } else if (b1 < -0.2541f) {
                e1 = -0.2541f;
                b1 = ((r->unk2DC - 0.9f) * (c1 * 0.8f + 0.2f) + 1.0f) * (b1 - e1) + e1;
            }
            d1 = b1 * (-D_80095994->f64 * 3.0f * D_80095994->f30 * D_801001F0);
            D_80088170 = (D_8015E5BC * (-D_80095994->f38 * D_801001F0 - D_80095994->f30 * D_80100108) - d1) * D_80095994->f40;
            D_80088174 = (D_8015E5BC * (D_80095994->f34 * D_801001F0 + D_80095994->f30 * D_80100108) + d1) * D_80095994->f40;
        } else {
            D_80088170 = -D_80095994->f64 * 1.1f * 0.5f;
            D_80088174 = D_80088170;
        }
        n = D_8015E630->angle[2];
        if (n < 0) {
            n = -n;
        }
        if (n <= 0x3FFFFFFF) {
            D_801021B0 = -D_80088170 * 0.91f;
            D_801021B4 = -D_80088174 * 0.91f;
            D_80100108 = func_8004239C(D_8015E630->unkE8, &D_801001F0);
            c1 = D_80095994->f30 * D_80095994->f48 * D_80100108;
            f1 = D_80095994->f30 * D_80095994->f50 * D_80100108;
            d1 = D_801001F0 * 0.5f;
            e1 = r->unkDC * r->unk2DC * D_80095994->f30 * D_801001F0 * D_801021B0 * D_80095994->f48;
            g1 = r->unkDC * r->unk2DC * D_80095994->f30 * D_801001F0 * D_801021B4 * D_80095994->f50;
            D_80088178 = D_80088170 * (d1 + c1) - e1;
            D_8008817C = D_80088170 * (d1 - c1) + e1;
            D_80088180 = D_80088174 * (d1 + f1) - g1;
            D_80088184 = D_80088174 * (d1 - f1) + g1;
        } else {
            D_80088178 = D_80096A3C * 0.5f;
            D_8008817C = D_80088178;
            D_80088180 = D_800903B8 * 0.5f;
            D_80088184 = D_80088180;
        }

        /* Mean ground normal under the four wheels. */
        D_801000F0.x = r->wheel[0].normal[0] + r->wheel[1].normal[0];
        D_801000F0.y = r->wheel[0].normal[1] + r->wheel[1].normal[1];
        D_801000F0.z = r->wheel[0].normal[2] + r->wheel[1].normal[2];
        D_801000F0.x += r->wheel[2].normal[0] + r->wheel[3].normal[0];
        D_801000F0.y += r->wheel[2].normal[1] + r->wheel[3].normal[1];
        D_801000F0.z += r->wheel[2].normal[2] + r->wheel[3].normal[2];
        D_801000F0.x *= 0.25f;
        D_801000F0.y *= 0.25f;
        D_801000F0.z *= 0.25f;
        D_80101D64 = &r->wheel[1];
        D_800920C4 = &r->wheel[0];
        D_800920C4 = &r->wheel[2];
        D_80101D64 = &r->wheel[3];
        D_80100108 = func_8004239C(D_8015E630->angle[1], &D_801001F0);
        D_800881B0.x = D_800881D8 * 0.599991f * D_801001F0;
        D_800881B0.y = 0.0f;
        D_800881B0.z = D_800881D8 * -0.599991f * D_80100108;
        a2 = D_800881B0.x * D_801000F0.x + D_801000F0.y * D_800881B0.y + D_800881B0.z * D_801000F0.z;
        if (a2 < 0.0f) {
            D_80103330 = a2 * -0.91f;
            D_80088178 += D_80103330 * D_80088178;
            D_8008817C += D_80103330 * D_8008817C;
            D_80088180 += D_80103330 * D_80088180;
            D_80088184 += D_80103330 * D_80088184;
        } else {
            D_80103330 = 0.0f;
        }
        if (D_80088178 > 0.0f) {
            D_80088178 = 0.0f;
        }
        if (D_8008817C > 0.0f) {
            D_8008817C = 0.0f;
        }
        if (D_80088180 > 0.0f) {
            D_80088180 = 0.0f;
        }
        if (D_80088184 > 0.0f) {
            D_80088184 = 0.0f;
        }
        D_8015E5BC = -D_80095994->f64 * 1.1f;
        D_80088170 = D_80088178 + D_8008817C;
        D_80088174 = D_80088180 + D_80088184;
        if (D_80088170 + D_80088174 < D_8015E5BC * 6.0f) {
            b2 = D_8015E5BC * 6.0f * func_80042A30(D_80088170 + D_80088174);
            D_80088178 *= b2;
            D_8008817C *= b2;
            D_80088180 *= b2;
            D_80088184 *= b2;
        }

        /* Throttle/steer weight transfer onto the four wheels. */
        b3 = r->unkE0 * 0.455f;
        if (b3 > 1.0f) {
            b3 = 1.0f;
        } else if (b3 < -0.9f) {
            b3 = -0.9f;
        }
        c3 = r->unkE8 * 0.0036525426f;
        if (c3 > 1.0f) {
            c3 = 1.0f;
        } else if (c3 < -1.0f) {
            c3 = -1.0f;
        }
        if (b3 < 0.0f) {
            c3 *= b3 + 1.0f;
        }
        b3 += c3;
        if (b3 > 1.0f) {
            b3 = 1.0f;
        } else if (b3 < -1.0f) {
            b3 = -1.0f;
        }
        D_80096A3C = D_8015E5BC * 0.0f + (1.0f - b3) * 0.5f * D_8015E5BC;
        D_800903B8 = D_8015E5BC - D_80096A3C;
        D_8015E5C4 = D_80096A3C * 0.5f;
        D_80103BB4 = D_8015E5C4;
        D_8010336C = D_800903B8 * 0.5f;
        D_8009709C = D_8010336C;
        D_8015E5C4 = r->unkB8 * 0.75f + D_8015E5C4 * 0.25f;
        D_80103BB4 = r->unkBC * 0.75f + D_80103BB4 * 0.25f;
        D_8010336C = r->unkC0 * 0.75f + D_8010336C * 0.25f;
        D_8009709C = r->unkC4 * 0.75f + D_8009709C * 0.25f;
        r->unkB8 = D_8015E5C4;
        r->unkBC = D_80103BB4;
        r->unkC0 = D_8010336C;
        r->unkC4 = D_8009709C;
        D_80100120 = -D_8015E5C4 * 0.91f;
        D_800959A4 = -D_80103BB4 * 0.91f;
        D_80096328 = -D_8010336C * 0.91f;
        D_80101F80 = -D_8009709C * 0.91f;
        D_801021B0 = D_80100120 + D_800959A4;
        D_801021B4 = D_80096328 + D_80101F80;
        D_8012C488 = D_801021B0 + D_801021B4;
        D_80096A3C = -D_801021B0 * 1.1f;
        D_800903B8 = -D_801021B4 * 1.1f;
        D_800970DC = func_80042A30(D_8012C488);
        D_800881D8 *= r->grip[0] * r->grip[0] * 0.75f + 0.25f;
        b3 = D_800881D8 * D_8012C488;
        D_800881B0.x = D_800881D8 * D_801001F0;
        D_800881B0.y = 0.0f;
        D_800881B0.z = -D_800881D8 * D_80100108;
        D_800903FC.x = b3 * D_801038A8->m[0][0];
        D_800903FC.y = 0.0f;
        D_800903FC.z = b3 * D_801038A8->m[2][0];
        D_800903FC.x -= D_800881DC * D_801038A8->m[0][0] + D_800881E0 * D_801038A8->m[0][2];
        D_800903FC.z -= D_800881DC * D_801038A8->m[2][0] + D_800881E0 * D_801038A8->m[2][2];
        if (r->vel[1] < 0.0f && r->unk104 >= 5 && r->vel[1] < -273.77777f) {
            r->vel[1] = -273.77777f;
        }
        D_80105D88.x = 0.0f;
        D_80105D88.y = 0.0f;
        D_80105D88.z = 0.0f;
        D_800881E4 = 0.0f;
        if (D_800881E0 > 0.0f) {
            D_800881E4 += D_800881E0;
        }
        D_80088198 = 0.0f;
        D_800881E8 = 0.0f;

        /* Front axle. */
        D_800920C4 = &r->wheel[0];
        D_80101D64 = &r->wheel[1];
        D_800920C4->flags &= ~0x3C;
        D_80101D64->flags &= ~0x3C;
        if (D_8009047C != 0) {
            D_801033E4.x = 0.0f;
            D_801033E4.y = 0.0f;
            D_801033E4.z = 0.0f;
            D_80088190 = 0.0f;
            D_80088194 = 0.0f;
            D_80088168 = 0.0f;
            D_80094964 = 0.0f;
            if (D_800920C4->flags & 0x80000000) {
                n = D_800920C4->surface;
                D_801033E4.x += D_800920C4->normal[0];
                D_801033E4.y += D_800920C4->normal[1];
                D_801033E4.z += D_800920C4->normal[2];
                a4 = -D_800920C4->len * D_80095994->f94;
                D_80088168 += D_80087290[n].z + D_80095994->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + D_80095994->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + D_80095994->f5C * D_80087348[n].y;
                if (a4 > 0.0f) {
                    b4 = D_80088178 * D_800CF61C->m[1][1] + a4;
                    D_80105D88.x += b4 * D_80095994->f34;
                    D_80094964 += a4;
                    D_80105D88.z -= b4 * 0.5f * D_80095994->f44;
                } else {
                    b4 = D_80088178 * D_800CF61C->m[1][1] - D_80095994->f18 * 1.1f;
                    D_80105D88.x += b4 * D_80095994->f34;
                    D_80105D88.z -= b4 * D_80095994->f44;
                }
            } else {
                c4 = D_80088178 * 0.91f;
                D_800903FC.y += (c4 - D_80095994->f18) * 1.375f;
                b4 = (c4 - 2.0f * D_80095994->f18) * 1.375f;
                D_80105D88.x += b4 * D_80095994->f34;
                D_80105D88.z -= b4 * D_80095994->f44;
            }
            if (D_80101D64->flags & 0x80000000) {
                n = D_80101D64->surface;
                D_801033E4.x += D_80101D64->normal[0];
                D_801033E4.y += D_80101D64->normal[1];
                D_801033E4.z += D_80101D64->normal[2];
                a4 = -D_80101D64->len * D_80095994->f94;
                D_80088168 += D_80087290[n].z + D_80095994->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + D_80095994->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + D_80095994->f5C * D_80087348[n].y;
                if (a4 > 0.0f) {
                    b4 = D_8008817C * D_800CF61C->m[1][1] + a4;
                    D_80105D88.x += b4 * D_80095994->f34;
                    D_80094964 += a4;
                    D_80105D88.z += b4 * 0.5f * D_80095994->f44;
                } else {
                    b4 = D_8008817C * D_800CF61C->m[1][1] - D_80095994->f18 * 1.1f;
                    D_80105D88.x += b4 * D_80095994->f34;
                    D_80105D88.z += b4 * D_80095994->f44;
                }
            } else {
                c4 = D_8008817C * 0.91f;
                D_800903FC.y += (c4 - D_80095994->f18) * 1.375f;
                b4 = (c4 - 2.0f * D_80095994->f18) * 1.375f;
                D_80105D88.x += b4 * D_80095994->f34;
                D_80105D88.z += b4 * D_80095994->f44;
            }
            D_801033E4.x *= D_80106724;
            D_801033E4.y *= D_80106724;
            D_801033E4.z *= D_80106724;
            D_800903FC.y += D_80094964 * D_801038A8->m[1][1];
            D_80088190 *= D_80106724;
            D_80088194 *= D_80106724;
            D_80088168 *= D_80106724;
            D_80100108 = func_8004239C(r->unk114, &D_801001F0);
            a4 = r->unkEC + r->angvel[1] * D_80095994->f34;
            D_80097090.x = a4 * D_801001F0 - r->unkE8 * D_80100108;
            D_80097090.z = a4 * D_80100108 + r->unkE8 * D_801001F0;
            a4 = D_800881B0.x * D_801033E4.x + D_800881B0.z * D_801033E4.z;
            D_8015E5BC = -D_80096A3C;
            D_80094964 = D_8015E5BC + 2.0f * D_80095994->f18 * 1.1f;
            if (a4 < 0.0f) {
                D_80094964 -= a4 * D_801021B0;
            }
            a4 = r->vel[0] * D_801033E4.x + r->vel[1] * D_801033E4.y + r->vel[2] * D_801033E4.z;
            if (a4 < 0.0f) {
                D_80094964 -= a4 * D_801021B0;
            }
            D_800881A4.x = 0.0f;
            D_800881A4.y = 0.0f;
            D_800881A4.z = 0.0f;
            D_800903FC.y += (D_80088178 + D_8008817C) * D_801033E4.y;
            D_8015E5BC += D_8009047C * D_80095994->f18 * 1.1f;
            b4 = D_8015E5BC * D_801033E4.x;
            c4 = D_8015E5BC * D_801033E4.z;
            d4 = b4 * D_800CF61C->m[0][0] + c4 * D_800CF61C->m[0][2];
            e4 = b4 * D_800CF61C->m[2][0] + c4 * D_800CF61C->m[2][2];
            f4 = b4 * D_800CF61C->m[1][0] + c4 * D_800CF61C->m[1][2];
            g4 = d4 * D_801001F0 - e4 * D_80100108;
            D_800881BC = 0.0f;
            h4 = d4 * D_80100108 + e4 * D_801001F0;
            if (D_800920C4->spin != 0.0f) {
                u4 = g4 * D_801001F0 + h4 * D_80100108;
            } else {
                u4 = 0.0f;
            }
            D_800903FC.x += u4 * D_801038A8->m[0][0] + f4 * D_801038A8->m[0][1];
            a4 = D_800881D8 * D_8012C488 * 0.5f;
            D_800881A4.z += h4 * D_801001F0 - g4 * D_80100108;
            D_800881A4.x -= a4 * D_801001F0;
            D_800881A4.z += a4 * D_80100108;
            D_800903FC.z += u4 * D_801038A8->m[2][0] + f4 * D_801038A8->m[2][1];
            if (r->grip[0] < 0.95f) {
                D_80088188 = r->grip[0] * 1.052f * (D_80088190 - D_80088194) + D_80088194;
            } else {
                D_80088188 = D_80088190;
            }
            a4 = r->grip[0] * D_80097090.x * D_801021B0;
            D_80088198 += D_80088188;
            b4 = D_8015E5BC * D_80088188;
            if (a4 < 0.0f) {
                b4 = -b4;
                if (b4 < a4) {
                    b4 = a4;
                }
            } else if (a4 > 0.0f) {
                if (a4 < b4) {
                    b4 = a4;
                }
            } else {
                b4 = 0.0f;
            }
            D_800881A4.z += b4 * D_80100108;
            D_800881A4.x -= b4 * D_801001F0;
            a4 = D_80097090.z * D_801021B0;
            if (D_800881C8 > 0.0f) {
                a4 += D_800881A4.z;
            }
            if (D_800920C4->spin == 0.0f && D_800881C8 > 0.0f) {
                b4 = D_8015E5BC * D_80088188;
            } else {
                b4 = D_800881C8 * func_80042A30(D_800920C4->f14) + D_8015E5BC * D_80088168;
            }
            if (a4 < 0.0f) {
                b4 = -b4;
                if (b4 < a4) {
                    b4 = a4;
                }
            } else if (a4 > 0.0f) {
                if (a4 < b4) {
                    b4 = a4;
                }
            } else {
                b4 = 0.0f;
            }
            D_800881A4.x -= b4 * D_80100108;
            D_800881A4.z -= b4 * D_801001F0;
            e4 = D_800881A4.x * 0.67f;
            e4 *= e4;
            if (D_800881A4.z < 0.0f) {
                f4 = D_800881A4.z * 0.67f;
            } else {
                f4 = D_800881A4.z * 0.8f;
            }
            f4 *= f4;
            g4 = D_80094964 * D_80088188 * boost;
            h4 = g4 * g4;
            if (e4 + f4 < h4) {
                if (r->grip[0] >= 0.95f) {
                    r->grip[0] = 1.0f;
                } else {
                    c4 = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[0] = c4 * r->grip[0] + (1.0f - c4);
                    if (r->grip[0] > 1.0f) {
                        r->grip[0] = 1.0f;
                    }
                }
                if (h4 * 0.94f < e4 + f4
                    || (D_800920C4->surface >= 3 && D_80101D64->surface < 3 ? r->grip[0] < 0.95f : r->grip[0] < 0.65f)) {
                    if (D_800881A4.z < 0.0f) {
                        D_800920C4->flags |= 0x20;
                        D_80101D64->flags |= 0x20;
                    }
                    if (f4 * 1.5f <= e4) {
                        D_800920C4->flags |= 4;
                        D_80101D64->flags |= 4;
                    } else if (e4 * 1.5f <= f4) {
                        D_800920C4->flags |= 8;
                        D_80101D64->flags |= 8;
                    } else {
                        D_800920C4->flags |= 0xC;
                        D_80101D64->flags |= 0xC;
                    }
                }
            } else {
                a4 = sqrtf(e4 + f4);
                h4 = g4 * func_80042A30(a4);
                if (r->grip[0] < h4) {
                    c4 = 0.98f - (boost - 1.0f) * 0.1f;
                } else {
                    c4 = (boost - 1.0f) * 0.1f + 0.69f;
                }
                r->grip[0] = c4 * r->grip[0] + (1.0f - c4) * h4;
                if (D_800881A4.z < 0.0f) {
                    D_800920C4->flags |= 0x20;
                    D_80101D64->flags |= 0x20;
                }
                if (f4 * 1.5f <= e4) {
                    D_800920C4->flags |= 4;
                    D_80101D64->flags |= 4;
                } else if (e4 * 1.5f <= f4) {
                    D_800920C4->flags |= 8;
                    D_80101D64->flags |= 8;
                } else {
                    D_800920C4->flags |= 0xC;
                    D_80101D64->flags |= 0xC;
                }
                D_800881A4.x *= h4;
                D_800881A4.z *= h4;
            }
            D_800881BC -= D_800881A4.z;
            if (D_800881BC < 0.0f) {
                D_800881BC = 0.0f;
            }
            if (D_800920C4->flags & 8) {
                a4 = (D_800920C4->spin + D_80101D64->spin) * 0.5f * D_80095994->f1C * func_80042A30(D_800920C4->f14) + D_800881BC;
                b4 = D_800881C8 * func_80042A30(D_800920C4->f14);
                if (a4 < 0.0f) {
                    b4 = -b4;
                } else if (a4 == 0.0f) {
                    b4 = 0.0f;
                }
                if (b4 < 0.0f) {
                    if (b4 < a4) {
                        b4 = a4;
                    }
                } else if (b4 > 0.0f) {
                    if (a4 < b4) {
                        b4 = a4;
                    }
                }
                D_800881BC -= b4;
            }
            D_800920C4->spin += D_800881BC * D_800920C4->f14 * D_80095994->f20 * 0.5f * 0.3f;
            D_80101D64->spin = D_800920C4->spin;
            D_800903FC.x += D_800881A4.x * D_801038A8->m[0][0] + D_800881A4.z * D_801038A8->m[0][2];
            D_800903FC.y += D_800881A4.x * D_801038A8->m[1][0] + D_800881A4.z * D_801038A8->m[1][2];
            D_800903FC.z += D_800881A4.x * D_801038A8->m[2][0] + D_800881A4.z * D_801038A8->m[2][2];
            if (D_800881A4.z < 0.0f) {
                D_800881E4 -= D_800881A4.z;
            }
        } else {
            if (r->grip[0] >= 0.95f) {
                r->grip[0] = 1.0f;
            } else {
                r->grip[0] = r->grip[0] * 0.98f + (1.0f - 0.98f);
                if (r->grip[0] > 1.0f) {
                    r->grip[0] = 1.0f;
                }
            }
            a4 = D_80095994->f18 * 2.2f;
            b4 = D_80088178 + D_8008817C - a4;
            D_80094964 = a4;
            D_800903FC.y += b4 * 1.25125f;
            if (D_80094B48 == 0) {
                D_80105D88.x += -a4 * D_80095994->f34;
            } else {
                D_80105D88.x += b4 * D_80095994->f3C;
            }
            D_800920C4->spin *= 0.98f;
            D_80101D64->spin *= 0.98f;
            b4 = (D_800920C4->spin + D_80101D64->spin) * 0.5f;
            a4 = D_800881C8 * D_80095994->f20 * 0.5f;
            if (b4 < 0.0f) {
                a4 = -a4;
            } else if (b4 == 0.0f) {
                a4 = 0.0f;
            }
            if (a4 < 0.0f) {
                if (a4 < b4) {
                    a4 = b4;
                }
            } else if (a4 > 0.0f) {
                if (b4 < a4) {
                    a4 = b4;
                }
            }
            D_800920C4->spin -= a4 * 0.3f;
            D_80101D64->spin = D_800920C4->spin;
        }

        /* Rear axle. */
        D_800920C4 = &r->wheel[2];
        D_80101D64 = &r->wheel[3];
        D_800920C4->flags &= ~0x3C;
        D_80101D64->flags &= ~0x3C;
        if (D_8012C2D8 != 0) {
            D_801033E4.x = 0.0f;
            D_801033E4.y = 0.0f;
            D_801033E4.z = 0.0f;
            D_80088190 = 0.0f;
            D_80088194 = 0.0f;
            D_80088168 = 0.0f;
            D_80094964 = 0.0f;
            if (D_800920C4->flags & 0x80000000) {
                n = D_800920C4->surface;
                D_801033E4.x += D_800920C4->normal[0];
                D_801033E4.y += D_800920C4->normal[1];
                D_801033E4.z += D_800920C4->normal[2];
                a5 = -D_800920C4->len * D_80095994->fA0;
                D_80088168 += D_80087290[n].z + D_80095994->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + D_80095994->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + D_80095994->f5C * D_80087348[n].y;
                if (a5 > 0.0f) {
                    b5 = D_80088180 * D_800CF61C->m[1][1] + a5;
                    D_80105D88.x += b5 * D_80095994->f38;
                    D_80094964 += a5;
                    D_80105D88.z -= b5 * 0.5f * D_80095994->f4C;
                } else {
                    b5 = D_80088180 * D_800CF61C->m[1][1] - D_80095994->f24 * 1.1f;
                    D_80105D88.x += b5 * D_80095994->f38;
                    D_80105D88.z -= b5 * D_80095994->f4C;
                }
            } else {
                c5 = D_80088180 * 0.91f;
                D_800903FC.y += (c5 - D_80095994->f24) * 1.375f;
                b5 = (c5 - 2.0f * D_80095994->f24) * 1.375f;
                D_80105D88.x += b5 * D_80095994->f38;
                D_80105D88.z -= b5 * D_80095994->f4C;
            }
            if (D_80101D64->flags & 0x80000000) {
                n = D_80101D64->surface;
                D_801033E4.x += D_80101D64->normal[0];
                D_801033E4.y += D_80101D64->normal[1];
                D_801033E4.z += D_80101D64->normal[2];
                a5 = -D_80101D64->len * D_80095994->fA0;
                D_80088168 += D_80087290[n].z + D_80095994->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + D_80095994->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + D_80095994->f5C * D_80087348[n].y;
                if (a5 > 0.0f) {
                    b5 = D_80088184 * D_800CF61C->m[1][1] + a5;
                    D_80105D88.x += b5 * D_80095994->f38;
                    D_80094964 += a5;
                    D_80105D88.z += b5 * 0.5f * D_80095994->f4C;
                } else {
                    b5 = D_80088184 * D_800CF61C->m[1][1] - D_80095994->f24 * 1.1f;
                    D_80105D88.x += b5 * D_80095994->f38;
                    D_80105D88.z += b5 * D_80095994->f4C;
                }
            } else {
                c5 = D_80088184 * 0.91f;
                D_800903FC.y += (c5 - D_80095994->f24) * 1.375f;
                b5 = (c5 - 2.0f * D_80095994->f24) * 1.375f;
                D_80105D88.x += b5 * D_80095994->f38;
                D_80105D88.z += b5 * D_80095994->f4C;
            }
            D_801033E4.x *= D_800970D8;
            D_801033E4.y *= D_800970D8;
            D_801033E4.z *= D_800970D8;
            D_80088190 *= D_800970D8;
            D_80088194 *= D_800970D8;
            D_800903FC.y += D_80094964 * D_801038A8->m[1][1];
            D_80097090.x = r->unkEC + r->angvel[1] * D_80095994->f38;
            D_80097090.z = r->unkE8;
            a5 = D_800881B0.x * D_801033E4.x + D_800881B0.z * D_801033E4.z;
            D_80088168 *= D_800970D8;
            D_80094964 = -D_800903B8 + 2.0f * D_80095994->f24 * 1.1f;
            if (a5 < 0.0f) {
                D_80094964 -= a5 * D_801021B4;
            }
            a5 = r->vel[0] * D_801033E4.x + r->vel[1] * D_801033E4.y + r->vel[2] * D_801033E4.z;
            if (a5 < 0.0f) {
                D_80094964 -= a5 * D_801021B4;
            }
            D_800881A4.x = 0.0f;
            D_800881A4.y = 0.0f;
            D_800881A4.z = 0.0f;
            D_800881BC = 0.0f;
            if (r->grip[1] < 0.95f) {
                D_80088188 = r->grip[1] * 1.052f * (D_80088190 - D_80088194) + D_80088194;
            } else {
                D_80088188 = D_80088190;
            }
            D_800903FC.y += (D_80088180 + D_80088184) * D_801033E4.y;
            D_8015E5BC = -D_800903B8;
            D_8015E5BC += D_8012C2D8 * D_80095994->f24 * 1.1f;
            b5 = D_8015E5BC * D_801033E4.x;
            c5 = D_8015E5BC * D_801033E4.z;
            d5 = b5 * D_800CF61C->m[0][0] + c5 * D_800CF61C->m[0][2];
            f5 = b5 * D_800CF61C->m[1][0] + c5 * D_800CF61C->m[1][2];
            D_80088198 += D_80088188;
            if (D_800920C4->spin == 0.0f) {
                d5 = 0.0f;
            }
            D_800903FC.x += d5 * D_801038A8->m[0][0] + f5 * D_801038A8->m[0][1];
            D_800881A4.z += b5 * D_800CF61C->m[2][0] + c5 * D_800CF61C->m[2][2];
            D_800903FC.z += d5 * D_801038A8->m[2][0] + f5 * D_801038A8->m[2][1];
            g5 = D_800881C0 * func_80042A30(D_800920C4->f14);
            D_800881A4.z += g5;
            a5 = r->grip[1] * D_80097090.x * D_801021B4;
            D_800881BC += g5;
            b5 = D_8015E5BC * D_80088188;
            if (a5 < 0.0f) {
                b5 = -b5;
                if (b5 < a5) {
                    b5 = a5;
                }
            } else if (a5 > 0.0f) {
                if (a5 < b5) {
                    b5 = a5;
                }
            } else {
                b5 = 0.0f;
            }
            a5 = D_80097090.z * D_801021B4;
            D_800881A4.x -= b5;
            if (D_800881CC > 0.0f) {
                a5 += D_800881A4.z;
            }
            if (D_800920C4->spin == 0.0f && D_800881CC > 0.0f) {
                b5 = D_8015E5BC * D_80088188;
            } else {
                b5 = D_800881CC * func_80042A30(D_800920C4->f14) + D_8015E5BC * D_80088168;
            }
            if (a5 < 0.0f) {
                b5 = -b5;
                if (b5 < a5) {
                    b5 = a5;
                }
            } else if (a5 > 0.0f) {
                if (a5 < b5) {
                    b5 = a5;
                }
            } else {
                b5 = 0.0f;
            }
            D_800881A4.x -= D_800881D8 * D_8012C488 * 0.5f;
            D_800881A4.z -= b5;
            e5 = D_800881A4.x * 0.67f;
            e5 *= e5;
            if (D_800881A4.z < 0.0f) {
                f5 = D_800881A4.z * 0.67f;
            } else {
                f5 = D_800881A4.z * 0.8f;
            }
            f5 *= f5;
            g5 = D_80094964 * D_80088188 * boost;
            if (r->flags & 0x800000) {
                g5 *= 0.67f;
            } else if (r->flags & 0x400000) {
                g5 *= 2.5f;
            }
            h5 = g5 * g5;
            if (e5 + f5 < h5) {
                if (r->grip[1] >= 0.95f) {
                    r->grip[1] = 1.0f;
                } else {
                    c5 = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[1] = c5 * r->grip[1] + (1.0f - c5);
                    if (r->grip[1] > 1.0f) {
                        r->grip[1] = 1.0f;
                    }
                }
                if (h5 * 0.94f < e5 + f5
                    || (D_800920C4->surface >= 3 && D_80101D64->surface >= 3 ? r->grip[1] < 0.95f : r->grip[1] < 0.65f)) {
                    if (D_800881A4.z < 0.0f) {
                        D_800920C4->flags |= 0x20;
                        D_80101D64->flags |= 0x20;
                    }
                    if (f5 * 1.5f <= e5) {
                        D_800920C4->flags |= 4;
                        D_80101D64->flags |= 4;
                    } else if (e5 * 1.5f <= f5) {
                        if (D_800881A4.z > 0.0f) {
                            D_800920C4->flags |= 0x18;
                            D_80101D64->flags |= 0x18;
                        } else {
                            D_800920C4->flags |= 8;
                            D_80101D64->flags |= 8;
                        }
                    } else {
                        D_800920C4->flags |= 4;
                        D_80101D64->flags |= 4;
                        if (D_800881A4.z > 0.0f) {
                            D_800920C4->flags |= 0x18;
                            D_80101D64->flags |= 0x18;
                        } else {
                            D_800920C4->flags |= 8;
                            D_80101D64->flags |= 8;
                        }
                    }
                }
            } else {
                a5 = sqrtf(e5 + f5);
                h5 = g5 * func_80042A30(a5);
                if (r->grip[1] < h5) {
                    c5 = 0.98f - (boost - 1.0f) * 0.1f;
                } else {
                    c5 = (boost - 1.0f) * 0.1f + 0.69f;
                }
                r->grip[1] = c5 * r->grip[1] + (1.0f - c5) * h5;
                if (D_800881A4.z < 0.0f) {
                    D_800920C4->flags |= 0x20;
                    D_80101D64->flags |= 0x20;
                }
                if (f5 * 1.5f <= e5) {
                    D_800920C4->flags |= 4;
                    D_80101D64->flags |= 4;
                } else if (e5 * 1.5f <= f5) {
                    if (D_800881A4.z > 0.0f) {
                        D_800920C4->flags |= 0x18;
                        D_80101D64->flags |= 0x18;
                    } else {
                        D_800920C4->flags |= 8;
                        D_80101D64->flags |= 8;
                    }
                } else {
                    D_800920C4->flags |= 4;
                    D_80101D64->flags |= 4;
                    if (D_800881A4.z > 0.0f) {
                        D_800920C4->flags |= 0x18;
                        D_80101D64->flags |= 0x18;
                    } else {
                        D_800920C4->flags |= 8;
                        D_80101D64->flags |= 8;
                    }
                }
                D_800881A4.x *= h5;
                D_800881A4.z *= h5;
            }
            D_800881BC -= D_800881A4.z;
            if (D_800881BC < 0.0f) {
                D_800881BC = 0.0f;
            }
            if (D_800920C4->flags & 8) {
                a5 = (D_800920C4->spin + D_80101D64->spin) * 0.5f * D_80095994->f28 * func_80042A30(D_800920C4->f14) + D_800881BC;
                b5 = D_800881CC * func_80042A30(D_800920C4->f14);
                if (a5 < 0.0f) {
                    b5 = -b5;
                } else if (a5 == 0.0f) {
                    b5 = 0.0f;
                }
                if (b5 < 0.0f) {
                    if (b5 < a5) {
                        b5 = a5;
                    }
                } else if (b5 > 0.0f) {
                    if (a5 < b5) {
                        b5 = a5;
                    }
                }
                D_800881BC -= b5;
            }
            a5 = D_800881BC * D_800920C4->f14 * D_80095994->f2C * 0.5f;
            D_800920C4->spin += a5 * 0.3f;
            D_80101D64->spin = D_800920C4->spin;
            if (((D_800920C4->flags >> 4) & 1) & (a5 > 0.0f)) {
                if (r->gear > 0) {
                    D_800881C4 = D_80097090.z * func_80042A30(D_800920C4->f14) * (D_80095994->gear[r->gear].ratio * r->unk2D4 * 572.95776f);
                    if (D_800881C4 >= 4500.0f) {
                        D_800920C4->flags &= ~0x18;
                        D_80101D64->flags &= ~0x18;
                    }
                }
            }
            D_800903FC.x += D_800881A4.x * D_801038A8->m[0][0] + D_800881A4.z * D_801038A8->m[0][2];
            D_800903FC.y += D_800881A4.x * D_801038A8->m[1][0] + D_800881A4.z * D_801038A8->m[1][2];
            D_800903FC.z += D_800881A4.x * D_801038A8->m[2][0] + D_800881A4.z * D_801038A8->m[2][2];
        } else {
            if (r->grip[1] >= 0.95f) {
                r->grip[1] = 1.0f;
            } else {
                r->grip[1] = r->grip[1] * 0.98f + (1.0f - 0.98f);
                if (r->grip[1] > 1.0f) {
                    r->grip[1] = 1.0f;
                }
            }
            a5 = D_80095994->f24 * 2.2f;
            b5 = D_80088180 + D_80088184 - a5;
            D_80094964 = a5;
            D_800903FC.y += b5 * 1.25125f;
            if (D_80094B48 == 0) {
                D_80105D88.x += -a5 * D_80095994->f38;
            } else {
                D_80105D88.x -= b5 * D_80095994->f3C;
            }
            D_800920C4->spin *= 0.98f;
            D_80101D64->spin *= 0.98f;
            if (D_800881CC <= D_800881C0) {
                if (D_800881C0 > 0.0f) {
                    D_800920C4->flags |= 0x10;
                    D_80101D64->flags |= 0x10;
                }
                a5 = (D_800881C0 - D_800881CC) * D_80095994->f2C * 0.5f;
            } else {
                D_800920C4->flags |= 0x20;
                D_80101D64->flags |= 0x20;
                b5 = (D_800920C4->spin + D_80101D64->spin) * 0.5f;
                a5 = (D_800881CC - D_800881C0) * D_80095994->f2C * 0.5f;
                if (b5 < 0.0f) {
                    a5 = -a5;
                } else if (b5 == 0.0f) {
                    a5 = 0.0f;
                }
                if (a5 < 0.0f) {
                    if (a5 < b5) {
                        a5 = b5;
                    }
                } else if (a5 > 0.0f) {
                    if (b5 < a5) {
                        a5 = b5;
                    }
                }
                a5 = -a5;
            }
            D_800920C4->spin += a5 * 0.3f;
            D_80101D64->spin = D_800920C4->spin;
        }

        /* Yaw damping from the tyre grip difference. */
        if (D_8009047C != 0 && D_8012C2D8 != 0 && !(r->flags & 0x10)) {
            D_80088198 *= 0.5f;
            r->angvel[1] *= 1.0f - D_80088198 * 0.08f;
            a6 = r->grip[0] - r->grip[1];
            if (a6 > 0.0f) {
                a6 *= r->unk20 * 0.005f;
                if (r->unkE8 > 0.0f) {
                    r->angvel[1] += a6;
                } else {
                    r->angvel[1] -= a6;
                }
                if (r->angvel[1] > 0.18f) {
                    r->angvel[1] = 0.18f;
                }
                if (r->angvel[1] < -0.18f) {
                    r->angvel[1] = -0.18f;
                }
            }
            D_800881A0 *= r->grip[0] * r->grip[0] * 0.75f + 0.25f;
            D_800881D4 = -D_80095994->f40 * D_800881A0;
            D_800881A0 = -D_80105EA8 * r->unkE8 * D_800881D4 * 6.8356525e8f;
            r->angle[1] += D_800881A0;
        }
        if (D_80094B48 != 0) {
            if ((r->flags & 2) && D_8009047C != 0) {
                D_80100108 = func_8004239C(r->unk114, &D_801001F0);
                D_801033E4.x = D_801038A8->m[0][0] * D_801001F0 - D_801038A8->m[0][2] * D_80100108;
                D_801033E4.y = D_801038A8->m[1][0] * D_801001F0 - D_801038A8->m[1][2] * D_80100108;
                D_801033E4.z = D_801038A8->m[2][0] * D_801001F0 - D_801038A8->m[2][2] * D_80100108;
                if (r->unkC8 & 1) {
                    D_800920C4 = &r->wheel[0];
                    a6 = D_800920C4->normal[0] * D_801033E4.x + D_800920C4->normal[1] * D_801033E4.y + D_800920C4->normal[2] * D_801033E4.z;
                    if (a6 > 0.7071f) {
                        a6 = 1.4142f - a6;
                    }
                    D_8006E650 += a6 * 1.4142271f;
                }
                if (r->unkC8 & 2) {
                    D_800920C4 = &r->wheel[1];
                    a6 = D_800920C4->normal[0] * D_801033E4.x + D_800920C4->normal[1] * D_801033E4.y + D_800920C4->normal[2] * D_801033E4.z;
                    if (a6 > 0.7071f) {
                        a6 = 1.4142f - a6;
                    }
                    D_8006E650 += a6 * 1.4142271f;
                }
            }
            if (D_80094B48 < 3) {
                b6 = D_801000F0.x * D_800CF61C->m[1][0] + D_801000F0.y * D_800CF61C->m[1][1] + D_801000F0.z * D_800CF61C->m[1][2];
                c6 = D_801000F0.x * D_800CF61C->m[2][0] + D_801000F0.y * D_800CF61C->m[2][1] + D_801000F0.z * D_800CF61C->m[2][2];
                a6 = func_800422D8(func_80042868(D_801000F0.x * D_800CF61C->m[0][0] + D_801000F0.y * D_800CF61C->m[0][1] + D_801000F0.z * D_800CF61C->m[0][2], b6));
                c6 = func_800422D8(func_80042868(c6, b6));
                b6 = (D_80095994->f64 + D_80095994->f18 + D_80095994->f24) * 0.66f;
                if (a6 > 0.0f) {
                    if (!(r->unkC8 & 5) && D_80105D88.z <= 0.0f) {
                        D_80105D88.z += a6 * b6 * 0.5f * (D_80095994->f44 + D_80095994->f4C);
                    }
                } else if (a6 < 0.0f && !(r->unkC8 & 0xA) && D_80105D88.z >= 0.0f) {
                    D_80105D88.z += a6 * b6 * 0.5f * (D_80095994->f44 + D_80095994->f4C);
                }
                if (c6 > 0.0f) {
                    if (!(r->unkC8 & 3) && D_80105D88.x >= 0.0f) {
                        D_80105D88.x -= c6 * b6 * D_80095994->f3C;
                    }
                } else if (c6 < 0.0f && !(r->unkC8 & 0xC) && D_80105D88.x <= 0.0f) {
                    D_80105D88.x -= c6 * b6 * D_80095994->f3C;
                }
            }
        } else {
            if ((r->angvel[0] < 0.0f) == (D_80105D88.x < 0.0f)) {
                D_80105D88.x *= 0.5f;
            } else if (r->angvel[0] > 0.0f) {
                a6 = D_80095994->f68 * -0.05f * r->angvel[0];
                if (a6 < D_80105D88.x) {
                    D_80105D88.x = a6;
                }
            }
            if ((r->angvel[2] < 0.0f) == (D_80105D88.z < 0.0f)) {
                D_80105D88.z *= 0.25f;
            } else {
                a6 = D_80095994->f78 * -0.2f * r->angvel[2];
                b6 = a6;
                if (b6 < 0.0f) {
                    b6 = -b6;
                }
                if (D_80105D88.z < 0.0f) {
                    if (-D_80105D88.z < b6) {
                        D_80105D88.z = a6;
                    }
                } else if (D_80105D88.z < b6) {
                    D_80105D88.z = a6;
                }
            }
        }

        /* Boost push. */
        if (r->flags & 0x1000) {
            if (D_8012C2D8 != 0) {
                a7 = r->throttle + 0.5f;
                if (a7 > 1.0f) {
                    a7 = 1.0f;
                }
                b7 = 39.11111f;
                if (r->flags & 0x01000000) {
                    b7 = 54.755554f;
                }
                a7 *= b7;
                b7 = func_8001A170(r);
                if (b7 < r->unkE8 + a7) {
                    a7 = b7 - r->unkE8;
                    if (a7 < 0.0f) {
                        a7 = 0.0f;
                    }
                }
                a7 *= D_8012C488;
                D_800903FC.x += a7 * D_801038A8->m[0][2];
                D_800903FC.y += a7 * D_801038A8->m[1][2];
                D_800903FC.z += a7 * D_801038A8->m[2][2];
            }
            r->flags &= 0xFEFFEFFF;
        }

        /* Integrate. */
        D_800881A4.x = D_800903FC.x * D_800CF61C->m[0][0] + D_800903FC.y * D_800CF61C->m[0][1] + D_800903FC.z * D_800CF61C->m[0][2];
        D_800881A4.y = D_800903FC.x * D_800CF61C->m[1][0] + D_800903FC.y * D_800CF61C->m[1][1] + D_800903FC.z * D_800CF61C->m[1][2];
        D_800881E8 *= D_800970DC;
        D_800881A4.z = D_800903FC.x * D_800CF61C->m[2][0] + D_800903FC.y * D_800CF61C->m[2][1] + D_800903FC.z * D_800CF61C->m[2][2];
        if ((D_800881A4.x < 0.0f) == (r->unkEC < 0.0f)) {
            if (r->unkEC < 0.0f) {
                a8 = -r->unkEC * 0.0036525426f;
            } else {
                a8 = r->unkEC * 0.0036525426f;
            }
            if (a8 > 1.0f) {
                a8 = 1.0f;
            } else if (a8 < 0.05f) {
                a8 = 0.0f;
            }
            a8 = 1.0f - a8;
            D_800881A4.x *= -(1.0f - a8 * (a8 * a8));
            D_800903FC.x = D_800881A4.x * D_801038A8->m[0][0] + D_800881A4.y * D_801038A8->m[0][1] + D_800881A4.z * D_801038A8->m[0][2];
            D_800903FC.y = D_800881A4.x * D_801038A8->m[1][0] + D_800881A4.y * D_801038A8->m[1][1] + D_800881A4.z * D_801038A8->m[1][2];
            D_800903FC.z = D_800881A4.x * D_801038A8->m[2][0] + D_800881A4.y * D_801038A8->m[2][1] + D_800881A4.z * D_801038A8->m[2][2];
        }
        r->accel[0] = D_800903FC.x * D_800970DC;
        r->accel[1] = D_800903FC.y * D_800970DC;
        r->accel[2] = D_800903FC.z * D_800970DC;
        r->vel[0] += D_80105EA8 * r->accel[0];
        r->vel[1] += D_80105EA8 * r->accel[1];
        r->vel[2] += D_80105EA8 * r->accel[2];
        r->angaccel[0] = D_80105D88.x * D_80095994->f6C;
        r->angaccel[1] = D_80105D88.y * D_80095994->f74;
        r->angaccel[2] = D_80105D88.z * D_80095994->gear[0].ratio;
        r->angvel[0] += D_80105EA8 * r->angaccel[0];
        r->angvel[1] += D_80105EA8 * r->angaccel[1];
        r->angvel[2] += D_80105EA8 * r->angaccel[2];
        if (r->angvel[1] > 0.18f) {
            r->angvel[1] = 0.18f;
        } else if (r->angvel[1] < -0.18f) {
            r->angvel[1] = -0.18f;
        }
        if (!(r->flags & 0x10)) {
            a8 = r->angvel[1];
            if (a8 < 0.0f) {
                a8 = -a8;
            }
            if (a8 > 0.06f) {
                func_8001A4CC(r, 1);
            }
        }
        if (D_80094B48 != 0) {
            if (D_8009047C != 0 && D_8012C2D8 != 0) {
                D_80097090.x = r->vel[0] * D_800CF61C->m[0][0] + r->vel[1] * D_800CF61C->m[0][1] + r->vel[2] * D_800CF61C->m[0][2];
                D_80097090.y = r->vel[0] * D_800CF61C->m[1][0] + r->vel[1] * D_800CF61C->m[1][1] + r->vel[2] * D_800CF61C->m[1][2];
                D_80097090.z = r->vel[0] * D_800CF61C->m[2][0] + r->vel[1] * D_800CF61C->m[2][1] + r->vel[2] * D_800CF61C->m[2][2];
                if (D_80097090.y < 0.0f) {
                    a8 = D_80095994->f98 * D_80095994->f98 * (D_80095994->fA4 * D_80095994->fA4);
                } else {
                    a8 = D_80095994->f9C * D_80095994->fA8;
                }
                D_80097090.y *= a8;
                r->vel[0] = D_80097090.x * D_801038A8->m[0][0] + D_80097090.y * D_801038A8->m[0][1] + D_80097090.z * D_801038A8->m[0][2];
                r->vel[1] = D_80097090.x * D_801038A8->m[1][0] + D_80097090.y * D_801038A8->m[1][1] + D_80097090.z * D_801038A8->m[1][2];
                r->vel[2] = D_80097090.x * D_801038A8->m[2][0] + D_80097090.y * D_801038A8->m[2][1] + D_80097090.z * D_801038A8->m[2][2];
            }
            if (r->angvel[0] > 0.0f) {
                r->angvel[0] *= D_80095994->f98 * D_80095994->f98;
                r->angvel[0] *= D_80095994->fA8 * D_80095994->fA8;
            } else {
                r->angvel[0] *= D_80095994->f9C * D_80095994->f9C;
                r->angvel[0] *= D_80095994->fA4 * D_80095994->fA4;
            }
            if ((r->angvel[2] < 0.0f) == (r->angle[2] < 0.0f)
                || (r->angvel[2] > 0.0f && (r->unkC8 & 5))
                || (r->angvel[2] < 0.0f && (r->unkC8 & 0xA))) {
                r->angvel[2] *= D_80095994->f98 * D_80095994->fA4;
                r->angvel[2] *= D_80095994->f9C * D_80095994->fA8;
            }
        }

        /* Suspension. */
        a9 = r->angvel[0];
        c9 = r->angvel[2];
        D_800920C4 = &r->wheel[0];
        D_800920C4->flags &= ~2;
        w9 = r->vel[0] * D_800CF61C->m[1][0] + r->vel[1] * D_800CF61C->m[1][1] + r->vel[2] * D_800CF61C->m[1][2];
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
        D_80094964 = a9 * D_8015E630->frontZ - c9 * D_800920C4->x + w9;
        D_800881A4.y = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * D_800881A4.y;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_80095994->f08 < D_800920C4->len) {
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
        D_80094964 = a9 * D_8015E630->frontZ - c9 * D_800920C4->x + w9;
        D_800881A4.y = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * D_800881A4.y;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_80095994->f08 < D_800920C4->len) {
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
        D_80094964 = a9 * D_8015E630->rearZ - c9 * D_800920C4->x + w9;
        D_800881A4.y = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * D_800881A4.y;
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
        if (D_80095994->f14 < D_800920C4->len) {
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
        D_80094964 = a9 * D_8015E630->rearZ - c9 * D_800920C4->x + w9;
        D_800881A4.y = D_80094964 - D_800920C4->f18;
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->f18 > 0.0f) {
            D_800920C4->f18 *= D_80095994->f98;
        } else {
            D_800920C4->f18 *= D_80095994->f9C;
        }
        if (D_800920C4->len <= D_80095994->f04) {
            D_80094964 = 0.0f;
        }
        D_800920C4->len += D_80105EA8 * 0.25f * D_800881A4.y;
        if (D_800920C4->len < D_80095994->f10) {
            D_800920C4->len = D_80095994->f10;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if ((D_800920C4->flags & 0x80000000) && D_80094964 < -3.911111f) {
                D_800920C4->flags |= 2;
            }
        }
        if (D_80095994->f14 < D_800920C4->len) {
            D_800920C4->len = D_80095994->f14;
            if (D_800920C4->f18 > 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
        }
        D_800920C4->y = D_80095994->f0C - D_800920C4->len;

        r->angle[0] += D_80105EA8 * r->angvel[0] * 6.8356525e8f;
        r->angle[1] += D_80105EA8 * r->angvel[1] * 6.8356525e8f;
        r->angle[2] += D_80105EA8 * r->angvel[2] * 6.8356525e8f;
        func_800183E4(r);
        UpdateOrientation(r);
        if (r->unkC8 & 0xC) {
            n = r->unk40;
            k = r->unk3C;
            D_800928D4[0] = func_80042868(((D_80095780[n].y + D_8009040C[n].y) - (D_80095780[k].y + D_8009040C[k].y)) * 0.5f,
                                          D_801038B0->height[n] - D_801038B0->height[k]);
            D_800928D4[2] = 0;
            D_800928D4[1] = D_8015E630->angle[1];
            func_800433A4(D_800928D4, D_8007F8A8);
            a9 = r->unk2E4 * r->unkF0 * func_8001A1DC(r);
            D_8015E67C = a9 * D_8007F8A8->m[0][2];
            D_8015E680 = a9 * D_8007F8A8->m[1][2];
            D_800970A0 = a9;
            D_8015E684 = a9 * D_8007F8A8->m[2][2];
        } else {
            D_8015E67C = 0.0f;
            D_8015E680 = 0.0f;
            D_8015E684 = 0.0f;
            D_800970A0 = 0.0f;
        }
        r->vel[0] += D_8015E67C;
        r->vel[1] += D_8015E680;
        r->vel[2] += D_8015E684;
        if (!(count & 1)) {
            n = func_80010C1C(r);
        } else {
            n = func_80010E04(r);
        }
        if (n != 0) {
            UpdateOrientation(r);
        }
        r->vel[0] -= D_8015E67C;
        r->vel[1] -= D_8015E680;
        r->vel[2] -= D_8015E684;

        /* Spin-out tracking. */
        if (r->flags & 0x10) {
            D_800881EC = r->angle[1] - D_800881EC;
            if (D_800881EC < 0.0f && D_800881EC < -2.1474836e9f) {
                D_800881EC += 4294967296.0f;
            }
            if (D_800881EC > 0.0f && D_800881EC > 2.1474836e9f) {
                D_800881EC -= 4294967296.0f;
            }
            D_800881EC *= 8.381903e-8f;
            r->unk110 = D_800881EC < 0.0f ? r->unk110 - D_800881EC : r->unk110 + D_800881EC;
            if ((D_8009599C != 0) & (count == 1)) {
                D_800881EC = 360.0f - r->unk110;
                while (D_800881EC > 360.0f) {
                    D_800881EC -= 360.0f;
                }
                a10 = func_8001A250(r);
                if ((r->angvel[1] < 0.0f) != (a10 < 0.0f)) {
                    if (a10 < 0.0f) {
                        b10 = a10 + 360.0f;
                    } else {
                        b10 = 360.0f - a10;
                    }
                } else {
                    b10 = a10;
                    if (b10 < 0.0f) {
                        b10 = -b10;
                    }
                }
                r->unk110 += D_800881EC - b10;
            }
            if (r->unk110 > 270.0f) {
                r->angvel[1] *= 0.99f;
            }
            if (r->angvel[1] < 0.0f ? -r->angvel[1] < 0.04f : r->angvel[1] < 0.04f) {
                if (r->angvel[1] < 0.0f) {
                    r->angvel[1] = -0.04f;
                } else {
                    r->angvel[1] = 0.04f;
                }
            }
            if (r->unk110 > 382.5f) {
                r->unk110 -= 360.0f;
            }
            if (r->unk110 > 348.75f) {
                r->unk110 = 0.0f;
                r->flags &= ~0x10;
                if (r->angvel[1] > 0.048f) {
                    r->angvel[1] = 0.048f;
                } else if (r->angvel[1] < -0.048f) {
                    r->angvel[1] = -0.048f;
                }
                if (r->flags & 2) {
                    func_8001A3CC(r);
                }
            }
        }
        UpdateWheelPositions(r);
        if (!(count & 1)) {
            if (r->flags & 0x02000000) {
                func_80040990(r);
            }
            func_8003D0A0(&r->wheel[0]);
        } else {
            func_8003D9B4(&r->wheel[0]);
        }
        r->unkCC = r->unkC8;
        r->unkC8 = 0;
        r->flags |= 0x10000;

        /* Ground contact. */
        D_80106004 = 0.0f;
        D_8012C2DC = 0.0f;
        D_8015E628 = 0.0f;
        D_8009712C = 0.0f;
        e11 = func_80042A30(D_801038A8->m[1][1]);
        D_800920C4 = &r->wheel[0];
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | ((D_800920C4->flags & 0x80000000) >> 1);
        if (D_800920C4->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        g11 = D_800920C4->ground;
        a11 = D_800920C4->pos[1] - g11;
        if (a11 > 0.0f) {
            a11 *= e11;
            b11 = (r->unk2CC * 0.4f + 0.1f) * D_80095994->f08;
            if (b11 < a11) {
                a11 = b11;
            }
            if (D_80095994->f08 < D_800920C4->len + a11) {
                a11 = D_80095994->f08 - D_800920C4->len;
            }
            D_800920C4->len += a11;
            D_800920C4->y = D_80095994->f00 - D_800920C4->len;
            D_800920C4->pos[1] -= a11 * D_801038A8->m[1][1];
        }
        if (D_800920C4->pos[1] <= g11 + 5.344f) {
            a11 = D_800920C4->pos[1] - g11;
            if (a11 < 0.0f) {
                D_80106004 = -a11;
                a11 = D_80106004 * 0.33f * e11;
                if (D_800920C4->len - a11 < D_80095994->f04) {
                    a11 = D_800920C4->len - D_80095994->f04;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f00 - D_800920C4->len;
                D_80106004 -= a11 * D_801038A8->m[1][1];
            }
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            r->unkC8 |= 1;
            D_800920C4->flags |= 0x80000000;
        }
        D_800920C4 = &r->wheel[1];
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | ((D_800920C4->flags & 0x80000000) >> 1);
        if (D_800920C4->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        g11 = D_800920C4->ground;
        a11 = D_800920C4->pos[1] - g11;
        if (a11 > 0.0f) {
            a11 *= e11;
            b11 = (r->unk2CC * 0.4f + 0.1f) * D_80095994->f08;
            if (b11 < a11) {
                a11 = b11;
            }
            if (D_80095994->f08 < D_800920C4->len + a11) {
                a11 = D_80095994->f08 - D_800920C4->len;
            }
            D_800920C4->len += a11;
            D_800920C4->y = D_80095994->f00 - D_800920C4->len;
            D_800920C4->pos[1] -= a11 * D_801038A8->m[1][1];
        }
        if (D_800920C4->pos[1] <= g11 + 5.344f) {
            a11 = D_800920C4->pos[1] - g11;
            if (a11 < 0.0f) {
                D_8012C2DC = -a11;
                a11 = D_8012C2DC * 0.33f * e11;
                if (D_800920C4->len - a11 < D_80095994->f04) {
                    a11 = D_800920C4->len - D_80095994->f04;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f00 - D_800920C4->len;
                D_8012C2DC -= a11 * D_801038A8->m[1][1];
            }
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            r->unkC8 |= 2;
            D_800920C4->flags |= 0x80000000;
        }
        D_800920C4 = &r->wheel[2];
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | ((D_800920C4->flags & 0x80000000) >> 1);
        if (D_800920C4->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        g11 = D_800920C4->ground;
        a11 = D_800920C4->pos[1] - g11;
        if (a11 > 0.0f) {
            a11 *= e11;
            b11 = (r->unk2CC * 0.4f + 0.1f) * D_80095994->f14;
            if (b11 < a11) {
                a11 = b11;
            }
            if (D_80095994->f14 < D_800920C4->len + a11) {
                a11 = D_80095994->f14 - D_800920C4->len;
            }
            D_800920C4->len += a11;
            D_800920C4->y = D_80095994->f0C - D_800920C4->len;
            D_800920C4->pos[1] -= a11 * D_801038A8->m[1][1];
        }
        if (D_800920C4->pos[1] <= g11 + 5.344f) {
            a11 = D_800920C4->pos[1] - g11;
            if (a11 < 0.0f) {
                D_8015E628 = -a11;
                a11 = D_8015E628 * 0.33f * e11;
                if (D_800920C4->len - a11 < D_80095994->f10) {
                    a11 = D_800920C4->len - D_80095994->f10;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f0C - D_800920C4->len;
                D_8015E628 -= a11 * D_801038A8->m[1][1];
            }
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            r->unkC8 |= 4;
            D_800920C4->flags |= 0x80000000;
        }
        D_800920C4 = &r->wheel[3];
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | ((D_800920C4->flags & 0x80000000) >> 1);
        if (D_800920C4->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        g11 = D_800920C4->ground;
        a11 = D_800920C4->pos[1] - g11;
        if (a11 > 0.0f) {
            a11 *= e11;
            b11 = (r->unk2CC * 0.4f + 0.1f) * D_80095994->f14;
            if (b11 < a11) {
                a11 = b11;
            }
            if (D_80095994->f14 < D_800920C4->len + a11) {
                a11 = D_80095994->f14 - D_800920C4->len;
            }
            D_800920C4->len += a11;
            D_800920C4->y = D_80095994->f0C - D_800920C4->len;
            D_800920C4->pos[1] -= a11 * D_801038A8->m[1][1];
        }
        if (D_800920C4->pos[1] <= g11 + 5.344f) {
            a11 = D_800920C4->pos[1] - g11;
            if (a11 < 0.0f) {
                D_8009712C = -a11;
                a11 = D_8009712C * 0.33f * e11;
                if (D_800920C4->len - a11 < D_80095994->f10) {
                    a11 = D_800920C4->len - D_80095994->f10;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f0C - D_800920C4->len;
                D_8009712C -= a11 * D_801038A8->m[1][1];
            }
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            r->unkC8 |= 8;
            D_800920C4->flags |= 0x80000000;
        }

        /* Wheels on loose ground (surface flag 2) slow the car on landing. */
        a11 = 0.0f;
        b11 = 0.0f;
        for (n = 0; n < 4; n++) {
            D_800920C4 = &r->wheel[n];
            if (D_80087338[D_800920C4->surface] & 2) {
                a11 += 1.0f;
                if (!(D_800920C4->flags & 0x80000000)) {
                    b11 += 1.0f;
                }
            }
        }
        if (r->unkC8 != 0) {
            if (!(r->flags & 0x08000000)) {
                if (a11 - b11 > 0.0f) {
                    r->flags |= 0x08000000;
                    if (r->unk104 >= 11) {
                        a11 *= 0.1f;
                    } else {
                        a11 = 0.2f;
                    }
                    if (r->unk2BC != 0) {
                        a11 *= 0.5f;
                    }
                    a11 = 1.0f - ((1.0f - D_80095994->f5C) * 0.5f + 0.5f) * a11;
                    r->vel[0] *= a11;
                    r->vel[2] *= a11;
                }
            } else if (a11 < 1.0f) {
                r->flags &= 0xF7FFFFFF;
            }
        } else if (a11 < 1.0f || r->unk104 >= 121) {
            r->flags &= 0xF7FFFFFF;
        }

        if (r->unkC8 != 0) {
            if (r->unkCC == 0 && (r->angvel[1] > 0.06f || r->angvel[1] < -0.06f)) {
                r->flags |= 0x10;
                r->grip[0] = 0.0f;
                r->grip[1] = 0.0f;
                r->wheel[0].flags |= 4;
                r->wheel[3].flags |= 4;
                r->wheel[1].flags |= 4;
                r->wheel[2].flags |= 4;
                r->vel[0] *= 0.5f;
                r->vel[2] *= 0.5f;
                func_80017F10(D_800874F0, r, 0xFF);
            }
            if (r->unk104 >= 11) {
                k = 0;
                if (r->vel[1] < 0.0f) {
                    k = -r->vel[1] * 0.09625668f + func_80046888();
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                }
                n = 0;
                if (k >= 3) {
                    n = (r->wheel[0].surface == 9) + (r->wheel[1].surface == 9) + (r->wheel[2].surface == 9) + (r->wheel[3].surface == 9);
                }
                k2 = 0x3CF;
                if (n < 2) {
                    func_80046AD4(r, n);
                    k2 = D_800874D0[k];
                }
                func_80017F10(k2, r, 0xFF);
                a11 = D_801000F0.y * 0.8f + (1.0f - D_801000F0.y);
                b11 = (1.0f - a11) * r->vel[1];
                if (r->unkC8 == 5) {
                    r->angvel[2] -= b11 * func_80042A30((D_8015E630->unk94 + D_8015E630->unkBC) * 0.5f);
                } else if (r->unkC8 == 0xA) {
                    r->angvel[2] -= b11 * func_80042A30((D_8015E630->unk80 + D_8015E630->unkA8) * 0.5f);
                }
                if (!(r->unkC8 & 0xC)) {
                    r->angvel[0] -= b11 * 0.25f * func_80042A30(D_8015E630->frontZ);
                } else if (!(r->unkC8 & 3)) {
                    r->angvel[0] -= b11 * 0.25f * func_80042A30(D_8015E630->rearZ);
                }
                r->vel[1] *= a11;
            } else {
                if (r->unk104 >= 5 && (r->flags & 2)) {
                    func_80017F10(D_800874F4[func_80046814(2)], r, 0xFF);
                }
            }
            if ((r->unkC8 == 5) | (r->unkC8 == 0xA) || (r->unkC8 == 3) | (r->unkC8 == 0xC)) {
                r->unkD0++;
            } else {
                if (r->unk104 == 0 && r->unkD0 >= 5 && (r->flags & 2)) {
                    func_80017F10(D_800874F4[func_80046814(2)], r, 0xFF);
                }
                r->unkD0 = 0;
            }
            r->unk104 = 0;
            D_801000F0.x = r->wheel[0].normal[0] + r->wheel[1].normal[0];
            D_801000F0.y = r->wheel[0].normal[1] + r->wheel[1].normal[1];
            D_801000F0.z = r->wheel[0].normal[2] + r->wheel[1].normal[2];
            D_801000F0.x += r->wheel[2].normal[0] + r->wheel[3].normal[0];
            D_801000F0.y += r->wheel[2].normal[1] + r->wheel[3].normal[1];
            D_801000F0.z += r->wheel[2].normal[2] + r->wheel[3].normal[2];
            D_80101D64 = &r->wheel[1];
            D_801000F0.x *= 0.25f;
            D_800920C4 = &r->wheel[0];
            D_800920C4 = &r->wheel[2];
            D_80101D64 = &r->wheel[3];
            D_801000F0.y *= 0.25f;
            D_801000F0.z *= 0.25f;
            n = 0;
            if (D_80106004 > 0.0f) {
                n = 1;
            }
            if (D_8012C2DC > 0.0f) {
                n |= 2;
            }
            if (D_8015E628 > 0.0f) {
                n |= 4;
            }
            if (D_8009712C > 0.0f) {
                n |= 8;
            }
            h11 = 0.0f;
            u11 = 0.0f;
            switch (n) {
            case 6:
            case 7:
            case 9:
            case 11:
            case 13:
            case 14:
            case 15:
                g11 = (D_80106004 + D_8012C2DC + D_8015E628 + D_8009712C) * 0.25f;
                r->pos[0] += g11 * D_801000F0.x;
                r->pos[1] += g11 * D_801000F0.y;
                r->pos[2] += g11 * D_801000F0.z;
                D_80106004 -= g11;
                D_8012C2DC -= g11;
                D_8015E628 -= g11;
                D_8009712C -= g11;
                h11 = ((D_8012C2DC + D_80106004) * func_80042A30(D_8015E630->frontZ) + (D_8009712C + D_8015E628) * func_80042A30(D_8015E630->rearZ)) * 0.5f;
                u11 = ((D_8012C2DC - D_80106004) * func_80042A30(r->wheel[0].x) + (D_8009712C - D_8015E628) * func_80042A30(r->wheel[2].x)) * 0.5f;
                break;
            case 3:
                g11 = (D_8012C2DC + D_80106004) * 0.5f;
                a11 = g11 * 0.5f * func_80042A30(D_801038A8->m[1][1]);
                D_800920C4 = &r->wheel[0];
                if (D_800920C4->len - a11 < D_80095994->f04) {
                    a11 = D_800920C4->len - D_80095994->f04;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f00 - D_800920C4->len;
                D_800920C4 = &r->wheel[1];
                D_80106004 -= a11 * D_801038A8->m[1][1];
                if (D_800920C4->len - a11 < D_80095994->f04) {
                    a11 = D_800920C4->len - D_80095994->f04;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f00 - D_800920C4->len;
                D_8012C2DC -= a11 * D_801038A8->m[1][1];
                g11 -= a11 * D_801038A8->m[1][1];
                g11 *= func_80042A30(D_8015E630->rearZ);
                r->pos[0] -= g11 * D_801000F0.x;
                r->pos[1] -= g11 * D_801000F0.y;
                r->pos[2] -= g11 * D_801000F0.z;
                h11 = (D_8012C2DC + D_80106004) * func_80042A30(D_8015E630->frontZ) * 0.5f;
                u11 = (D_8012C2DC - D_80106004) * func_80042A30(r->wheel[0].x);
                break;
            case 12:
                g11 = (D_8009712C + D_8015E628) * 0.5f;
                a11 = g11 * 0.5f * func_80042A30(D_801038A8->m[1][1]);
                D_800920C4 = &r->wheel[2];
                if (D_800920C4->len - a11 < D_80095994->f10) {
                    a11 = D_800920C4->len - D_80095994->f10;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f0C - D_800920C4->len;
                D_800920C4 = &r->wheel[3];
                D_80106004 -= a11 * D_801038A8->m[1][1];
                if (D_800920C4->len - a11 < D_80095994->f10) {
                    a11 = D_800920C4->len - D_80095994->f10;
                }
                D_800920C4->len -= a11;
                D_800920C4->y = D_80095994->f0C - D_800920C4->len;
                D_8009712C -= a11 * D_801038A8->m[1][1];
                g11 -= a11 * D_801038A8->m[1][1];
                g11 *= func_80042A30(D_8015E630->frontZ);
                r->pos[0] += g11 * D_801000F0.x;
                r->pos[1] += g11 * D_801000F0.y;
                r->pos[2] += g11 * D_801000F0.z;
                h11 = (D_8009712C + D_8015E628) * func_80042A30(D_8015E630->rearZ) * 0.5f;
                u11 = (D_8009712C - D_8015E628) * func_80042A30(r->wheel[2].x);
                break;
            case 5:
                g11 = (D_80106004 + D_8015E628) * 0.5f * func_80042A30(r->wheel[3].x);
                r->pos[0] -= g11 * D_801000F0.x;
                r->pos[1] -= g11 * D_801000F0.y;
                r->pos[2] -= g11 * D_801000F0.z;
                h11 = D_80106004 * func_80042A30(D_8015E630->frontZ) + D_8015E628 * func_80042A30(D_8015E630->rearZ);
                u11 = -(D_80106004 * func_80042A30(r->wheel[0].x) + D_8015E628 * func_80042A30(r->wheel[2].x)) * 0.5f;
                break;
            case 10:
                g11 = (D_8012C2DC + D_8009712C) * 0.5f * func_80042A30(r->wheel[2].x);
                r->pos[0] += g11 * D_801000F0.x;
                r->pos[1] += g11 * D_801000F0.y;
                r->pos[2] += g11 * D_801000F0.z;
                h11 = D_8012C2DC * func_80042A30(D_8015E630->frontZ) + D_8009712C * func_80042A30(D_8015E630->rearZ);
                u11 = -(D_8012C2DC * func_80042A30(r->wheel[1].x) + D_8009712C * func_80042A30(r->wheel[3].x)) * 0.5f;
                break;
            case 1:
                h11 = D_80106004 * func_80042A30(D_8015E630->frontZ);
                u11 = -D_80106004 * func_80042A30(r->wheel[0].x);
                break;
            case 2:
                h11 = D_8012C2DC * func_80042A30(D_8015E630->frontZ);
                u11 = -D_8012C2DC * func_80042A30(r->wheel[1].x);
                break;
            case 4:
                h11 = D_8015E628 * func_80042A30(D_8015E630->rearZ);
                u11 = -D_8015E628 * func_80042A30(r->wheel[2].x);
                break;
            case 8:
                h11 = D_8009712C * func_80042A30(D_8015E630->rearZ);
                u11 = -D_8009712C * func_80042A30(r->wheel[3].x);
                break;
            }
            h11 *= 2.2557654e8f;
            u11 *= 2.2557654e8f;
            if (h11 > 5.368709e8f) {
                h11 *= 0.5f;
            }
            r->angle[0] += h11;
            r->angle[2] += u11;
            if (((g11 != 0.0f) | (h11 != 0.0f)) || u11 != 0.0f) {
                D_8015E630->angle[0] = func_8002837C(&r->angle[0]);
                D_8015E630->angle[1] = func_8002837C(&r->angle[1]);
                D_8015E630->angle[2] = func_8002837C(&r->angle[2]);
                func_80042E70(D_8015E630->angle, r->pos, D_801038A8, D_800CF61C);
                D_8007F8D0[r->id] = D_801038A8;
                D_8007F8D4[r->id] = D_800CF61C;
                UpdateWheelPositions(r);
            }
        } else {
            r->unkD0 = 0;
            r->unk104++;
            r->flags |= 0x20000;
        }

        /* Speeds in the car frame. */
        r->unkE8 = r->vel[0] * D_800CF61C->m[2][0] + r->vel[1] * D_800CF61C->m[2][1] + r->vel[2] * D_800CF61C->m[2][2];
        r->unkEC = r->vel[0] * D_800CF61C->m[0][0] + r->vel[1] * D_800CF61C->m[0][1] + r->vel[2] * D_800CF61C->m[0][2];
        D_80100108 = func_800421A8(r->unkF8 - D_8015E630->angle[1], &D_801001F0);
        a12 = r->unkEC * D_80100108 + r->unkE8 * D_801001F0;
        if (a12 < 0.0f) {
            a12 = -a12;
        }
        r->unkF0 = a12;
        if (r->unkC8 != 0) {
            r->unkF4 = a12 + D_800970A0;
        } else if (r->gear != 0) {
            r->unkF4 = r->rpm * func_80042A30(D_80095994->gear[r->gear].ratio * r->unk2D4) * 0.0017453294f * r->wheel[2].f14 + r->unk2E4;
        }
        if (r->unkF0 > 0.7822222f) {
            if (D_80100108 < 0.0f) {
                D_80103330 -= D_80100108;
            } else {
                D_80103330 += D_80100108;
            }
        }
        if (D_80103330 > 1.0f) {
            D_80103330 = 1.0f;
        }
        r->unkE4 = r->unkE4 * 0.67f + D_80103330 * 0.33f;
        a12 = r->unkE8;
        r->unkE0 = r->unkE0 * 0.65f + (r->accel[0] * D_800CF61C->m[2][0] + r->accel[1] * D_800CF61C->m[2][1] + r->accel[2] * D_800CF61C->m[2][2] + D_800881E8) * 0.35f;
        if (a12 < 1.0f && a12 > -1.0f) {
            a12 = 0.0f;
        }
        D_800920C4 = &r->wheel[0];
        b12 = a12 * func_80042A30(r->wheel[0].f14);
        if (!(D_800920C4->flags & 8) && (D_800920C4->flags & 0xC0000000)) {
            D_800920C4->spin = b12;
        }
        D_800920C4 = &r->wheel[1];
        if (!(D_800920C4->flags & 8) && (D_800920C4->flags & 0xC0000000)) {
            D_800920C4->spin = b12;
        }
        D_800920C4 = &r->wheel[2];
        b12 = a12 * func_80042A30(r->wheel[2].f14);
        if (!(D_800920C4->flags & 8) && (D_800920C4->flags & 0xC0000000)) {
            D_800920C4->spin = b12;
        }
        D_800920C4 = &r->wheel[3];
        if (!(D_800920C4->flags & 8) && (D_800920C4->flags & 0xC0000000)) {
            D_800920C4->spin = b12;
        }
    }

    /* Skid marks and dust. */
    func_80018848(r, D_8015E630);
    if (D_8015E630->unk14 & D_8007F95C) {
        if (r->unk2BC != 0 && r->gear > 0 && r->unkE8 > 20.0f) {
            func_8003BC50(r, 2);
            func_8003BC50(r, 3);
            return;
        }
        k = 0;
        D_800920C4 = &r->wheel[0];
        D_80101D64 = &r->wheel[1];
        n = r->wheel[0].flags | r->wheel[1].flags;
        count = r->flags & 0x30;
        count |= n & 4;
        if ((n & 0x20) && r->grip[0] < 0.25f) {
            k = 1;
        }
        count |= k;
        if (r->flags & 2) {
            count |= D_80105D94 == 0 && D_8009047C != 0;
            if (count != 0) {
                func_8003BAE8(r, 0, k);
                func_8003BAE8(r, 1, k);
            } else if (r->unkF0 > 1.5644444f) {
                if (D_80087338[D_800920C4->surface] != 0) {
                    func_8003BAE8(r, 0, k);
                }
                if (D_80087338[D_80101D64->surface] != 0) {
                    func_8003BAE8(r, 1, k);
                }
            }
        }
        k = 0;
        D_800920C4 = &r->wheel[2];
        D_80101D64 = &r->wheel[3];
        n = r->wheel[2].flags | r->wheel[3].flags;
        count |= (r->unk2BC >= 91) | (n & 0x10) | (n & 4);
        if ((n & 0x20) && r->grip[1] < 0.25f) {
            k = 1;
        }
        count |= k;
        count |= D_80096A9C == 0 && D_8012C2D8 != 0;
        if (count != 0) {
            func_8003BAE8(r, 2, k);
            func_8003BAE8(r, 3, k);
        } else if (r->unkF0 > 1.5644444f) {
            if (D_80087338[D_800920C4->surface] != 0) {
                func_8003BAE8(r, 2, k);
            }
            if (D_80087338[D_80101D64->surface] != 0) {
                func_8003BAE8(r, 3, k);
            }
        }
    }
}
