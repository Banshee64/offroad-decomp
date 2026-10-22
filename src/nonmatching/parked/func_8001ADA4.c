/* Parked draft (2026-10-22, pass 29): first semantic draft of the racer
 * ground-physics step (9,708 bytes). kscore 30 of 2,426 lines raw, 19 with
 * registers masked. Known:
 * - i is both the wheel-count loop index and the sub-step counter (s5).
 * - Per-wheel flag shift through a u32 temp (k = (flags & 0x80000000) >> 1).
 * - D_80090400 is an array (its accesses go through a hoisted address);
 *   D_80097090 is a Vec3f (in-struct store ordering vs r->vel reloads);
 *   D_80105D90 and D_801033E8 are read through their own symbols (absolute
 *   addresses) in one spot each, aliasing D_80105D88.z / D_801033E4.y.
 * - Friction factors multiply into one variable in each arm (a *= ...).
 * - The no-contact axle branches go through a temp (g = x * M[1][1]); the
 *   contact branch publishes D_80094964 via g; suspension clamps compare
 *   len > max; the ground height is read into g before the penetration test.
 * - Float locals were assigned per role by a role-variable climb (224 -> 30).
 * Left: the second axle-force block's schedule (retail computes the
 *   f30*f48*sin product before cos*0.5; 14 lines), the ground - 5.344 temp
 *   register (retail reuses the ground register, 4 x 2 lines) and the F1
 *   no-contact temp register (f10 vs f12).
 * 2026-10-22 (pass 30): 30 -> 18 raw.
 * - The penetration test subtracts in place: `g -= 5.344f; a = pos[1] - g;`
 *   (retail reuses the ground register).
 * - Second axle block: c, d, then `f = f50 * f30 * sin`.
 * Left (18 lines):
 * - Second axle block: retail reloads f30 for f. Our CSE merges the two
 *   f30 loads because no store lies between them. A scalar store
 *   between them (as in the first axle block, where D_80096A3C is stored)
 *   would force the reload, but all 104 valid statement orders of c/d/f
 *   and the four stores, in both operand orders, score >= 18.
 * - F1 no-contact temp: c is one pseudo for the axle product (retail
 *   f14) and this temp (retail f12); ours conflicts with f0-f8 and gets
 *   f10. Splitting the roles into two variables costs about 46 lines
 *   elsewhere in global allocation. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef float Mtx34[3][4];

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
    float f7C;
    float f80;
    float f84;
    float f88;
    float f8C;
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
    u8 pad44[0x4C - 0x44];
    u32 surface;
    u8 pad50[0x68 - 0x50];
} Wheel; /* 0x68 bytes */

typedef struct {
    u8 pad0[0x3C];
    s32 angle[3];
    u8 pad48[0x6C - 0x48];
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
    u8 pad14[0x20 - 0x14];
    float unk20;
    float throttle;
    u8 pad28[0x6C - 0x28];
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
    u8 padC8[0xD4 - 0xC8];
    float unkD4;
    float rpm;
    u8 padDC[0x104 - 0xDC];
    s32 unk104;
    u8 pad108[0x114 - 0x108];
    float unk114;
    Wheel wheel[4];
} Racer;

typedef struct {
    float x, y, z;
} Vec3f;

extern void func_80018848(Racer *, Body *);
extern void func_8001AD40(Racer *);
extern s32 func_8002837C(float *);
extern void func_8003D0A0(Wheel *);
extern void func_8003D9B4(Wheel *);
extern float func_8004239C(s32, float *);
extern float func_80042A30(float);
extern void func_80042E70(s32 *, float *, Mtx34 *, Mtx34 *);

extern float D_8006D188;
extern float D_8006EDC0[];
extern Mtx34 *D_8007F8C8;
extern Mtx34 *D_8007F8CC;
extern Mtx34 **D_8007F8D0;
extern Mtx34 **D_8007F8D4;
extern float D_80087508;
extern float D_80088164;
extern float D_800903B8;
extern float D_80090400[];
extern s32 D_8009047C;
extern Wheel *D_800920C4;
extern float D_80094964;
extern s32 D_80094B48;
extern Params *D_80095994;
extern float D_800959A4;
extern float D_80096328;
extern float D_80096A3C;
extern s32 D_80096A9C;
extern Vec3f D_80097090;
extern float D_8009709C;
extern float D_800970D8;
extern Mtx34 *D_800CF61C;
extern float D_80100108;
extern float D_80100120;
extern float D_801001F0;
extern Wheel *D_80101D64;
extern float D_80101D68;
extern float D_80101F80;
extern float D_801021B0;
extern float D_801021B4;
extern float D_8010336C;
extern Vec3f D_801033E4;
extern float D_801033E8;
extern Mtx34 *D_801038A8;
extern float D_80103BB4;
extern Vec3f D_80105D88;
extern float D_80105D90;
extern s32 D_80105D94;
extern float D_80105EA8;
extern s32 D_80105FFC;
extern float D_80106724;
extern s32 D_8012C258;
extern s32 D_8012C2D8;
extern float D_8012C488;
extern float D_8015E5BC;
extern float D_8015E5C4;
extern Body *D_8015E630;

/* Racer physics step on the ground: D_80105FFC sub-steps of wheel contact,
   engine, axle forces, friction, suspension and orientation. */
void func_8001ADA4(Racer *r)
{
    s32 i;
    u32 k;
    float a;
    float b;
    float c;
    float d;
    float e;
    float f;
    float g;

    D_80094B48 = 0;
    D_8009047C = 0;
    D_8012C2D8 = 0;
    D_80095994 = r->params;
    D_8015E630 = r->body;
    for (i = 0; i < 4; i++) {
        D_800920C4 = &r->wheel[i];
        if (D_800920C4->flags & 0x80000000) {
            D_80094B48++;
            if (i < 2) {
                D_8009047C++;
            } else {
                D_8012C2D8++;
            }
        }
    }
    D_801038A8 = &D_8007F8C8[r->id];
    D_800CF61C = &D_8007F8CC[r->id];
    func_8001AD40(r);
    for (i = D_80105FFC; i > 0; i--) {
        r->unk114 = r->unk20 * D_80095994->f54 * 4.0f;
        r->flags |= 0x10000;
        D_800920C4 = &r->wheel[0];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_8012C258 = D_80094B48;
        D_80094B48 = 0;
        D_80096A9C = D_8012C2D8;
        D_8012C2D8 = 0;
        D_80105D94 = D_8009047C;
        D_8009047C = 0;
        D_80094964 = D_800920C4->len * D_80095994->f94 - D_80095994->f18 * 1.1f * (*D_800CF61C)[1][1];
        a = D_80094964 * func_80042A30(D_80095994->f18);
        if (a > 0.0f) {
            a *= D_80095994->f98;
        } else {
            a *= D_80095994->f9C;
        }
        D_800920C4->f18 += a;
        if (D_800920C4->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = D_800920C4->ground;
        if (D_800920C4->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = D_800920C4->pos[1] - g;
            D_800920C4->len += a;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if (D_800920C4->len < D_80095994->f04) {
                D_800920C4->flags |= 2;
                if (r->angvel[0] < 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] > 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                D_800920C4->len = D_80095994->f04;
            } else {
                D_800920C4->flags &= ~2;
            }
            D_80094B48++;
            D_8009047C++;
            D_800920C4->flags |= 0x80000000;
        }

        D_800920C4 = &r->wheel[1];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_80094964 = D_800920C4->len * D_80095994->f94 - D_80095994->f18 * 1.1f * (*D_800CF61C)[1][1];
        a = D_80094964 * func_80042A30(D_80095994->f18);
        if (a > 0.0f) {
            a *= D_80095994->f98;
        } else {
            a *= D_80095994->f9C;
        }
        D_800920C4->f18 += a;
        if (D_800920C4->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = D_800920C4->ground;
        if (D_800920C4->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = D_800920C4->pos[1] - g;
            D_800920C4->len += a;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if (D_800920C4->len < D_80095994->f04) {
                D_800920C4->flags |= 2;
                if (r->angvel[0] < 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] < 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                D_800920C4->len = D_80095994->f04;
            } else {
                D_800920C4->flags &= ~2;
            }
            D_80094B48++;
            D_8009047C++;
            D_800920C4->flags |= 0x80000000;
        }

        D_800920C4 = &r->wheel[2];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_80094964 = D_800920C4->len * D_80095994->fA0 - D_80095994->f24 * 1.1f * (*D_800CF61C)[1][1];
        a = D_80094964 * func_80042A30(D_80095994->f24);
        if (a > 0.0f) {
            a *= D_80095994->fA4;
        } else {
            a *= D_80095994->fA8;
        }
        D_800920C4->f18 += a;
        if (D_800920C4->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = D_800920C4->ground;
        if (D_800920C4->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = D_800920C4->pos[1] - g;
            D_800920C4->len += a;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if (D_800920C4->len < D_80095994->f10) {
                D_800920C4->flags |= 2;
                if (r->angvel[0] > 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] > 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                D_800920C4->len = D_80095994->f10;
            } else {
                D_800920C4->flags &= ~2;
            }
            D_80094B48++;
            D_8012C2D8++;
            D_800920C4->flags |= 0x80000000;
        }

        D_800920C4 = &r->wheel[3];
        k = (D_800920C4->flags & 0x80000000) >> 1;
        D_800920C4->flags = (D_800920C4->flags & 0x3FFFFFFF) | k;
        D_80094964 = D_800920C4->len * D_80095994->fA0 - D_80095994->f24 * 1.1f * (*D_800CF61C)[1][1];
        a = D_80094964 * func_80042A30(D_80095994->f24);
        if (a > 0.0f) {
            a *= D_80095994->fA4;
        } else {
            a *= D_80095994->fA8;
        }
        D_800920C4->f18 += a;
        if (D_800920C4->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = D_800920C4->ground;
        if (D_800920C4->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = D_800920C4->pos[1] - g;
            D_800920C4->len += a;
            if (D_800920C4->f18 < 0.0f) {
                D_800920C4->f18 = 0.0f;
            }
            if (D_800920C4->len < D_80095994->f10) {
                D_800920C4->flags |= 2;
                if (r->angvel[0] > 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] < 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                D_800920C4->len = D_80095994->f10;
            } else {
                D_800920C4->flags &= ~2;
            }
            D_80094B48++;
            D_8012C2D8++;
            D_800920C4->flags |= 0x80000000;
        }

        if (D_80094B48 != 0) {
            D_80101D68 = D_8006EDC0[D_80094B48];
            D_80106724 = D_8006EDC0[D_8009047C];
            D_800970D8 = D_8006EDC0[D_8012C2D8];
        } else {
            r->flags |= 0x20000;
            r->unk104++;
            D_80101D68 = D_80087508;
            D_80106724 = D_80087508;
            D_800970D8 = D_80087508;
        }

        /* Engine speed. */
        D_80088164 = r->throttle * 8000.0f;
        if (r->flags & 0x400) {
            r->unkD4 = r->unkD4 * 0.5f + D_80088164 * 0.5f;
        } else {
            r->unkD4 = r->unkD4 * 0.75f + D_80088164 * 0.25f;
        }
        D_80088164 = r->unkD4;
        D_80088164 -= r->rpm;
        if (D_80088164 > 0.0f) {
            r->rpm += D_80088164 * 0.125f;
        } else {
            r->rpm += D_80088164 * 0.0625f;
        }
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < D_8006D188) {
            r->rpm = D_8006D188;
        }

        /* Axle forces. */
        D_80100108 = func_8004239C(D_8015E630->angle[0], &D_801001F0);
        D_8015E5BC = -D_80095994->f64 * 1.1f;
        a = r->rpm * 0.2f * 0.000125f;
        D_80096A3C = D_8015E5BC * ((-D_80095994->f38 * D_801001F0 - D_80095994->f30 * D_80100108) * D_80095994->f40 - a);
        D_800903B8 = D_8015E5BC * ((D_80095994->f34 * D_801001F0 + D_80095994->f30 * D_80100108) * D_80095994->f40 + a);
        if (D_80096A3C > 0.0f) {
            D_80096A3C = 0.0f;
        }
        if (D_800903B8 > 0.0f) {
            D_800903B8 = 0.0f;
        }
        D_801021B0 = -D_80096A3C * 0.91f;
        D_801021B4 = -D_800903B8 * 0.91f;
        D_80100108 = func_8004239C(D_8015E630->angle[2], &D_801001F0);
        c = D_80095994->f30 * D_80095994->f48 * D_80100108;
        d = D_801001F0 * 0.5f;
        f = D_80095994->f50 * D_80095994->f30 * D_80100108;
        D_8015E5C4 = D_80096A3C * (d + c);
        D_80103BB4 = D_80096A3C * (d - c);
        D_8010336C = D_800903B8 * (d + f);
        D_8009709C = D_800903B8 * (d - f);
        if (D_8015E5C4 > 0.0f) {
            D_8015E5C4 = 0.0f;
        }
        if (D_80103BB4 > 0.0f) {
            D_80103BB4 = 0.0f;
        }
        D_80100120 = -D_8015E5C4 * 0.91f;
        D_800959A4 = -D_80103BB4 * 0.91f;
        r->unkB8 = D_8015E5C4;
        r->unkBC = D_80103BB4;
        r->unkC0 = D_8010336C;
        r->unkC4 = D_8009709C;
        if (D_8010336C > 0.0f) {
            D_8010336C = 0.0f;
        }
        if (D_8009709C > 0.0f) {
            D_8009709C = 0.0f;
        }
        D_80096328 = -D_8010336C * 0.91f;
        D_80101F80 = -D_8009709C * 0.91f;
        D_80090400[0] = 0.0f;
        D_80105D88.x = 0.0f;
        D_80105D88.z = 0.0f;
        D_801021B0 = D_80100120 + D_800959A4;
        D_801021B4 = D_80096328 + D_80101F80;
        D_8012C488 = D_801021B0 + D_801021B4;
        D_80096A3C = -D_801021B0 * 1.1f;
        D_800903B8 = -D_801021B4 * 1.1f;

        /* Front axle. */
        D_800920C4 = &r->wheel[0];
        D_80101D64 = &r->wheel[1];
        D_800920C4->flags &= ~0x3C;
        D_80101D64->flags &= ~0x3C;
        if (D_8009047C != 0) {
            D_801033E4.x = 0.0f;
            D_801033E4.y = 0.0f;
            D_801033E4.z = 0.0f;
            D_80094964 = 0.0f;
            D_8015E5BC = 0.0f;
            if (r->wheel[0].flags & 0x80000000) {
                D_801033E4.x += r->wheel[0].normal[0];
                D_801033E4.y += r->wheel[0].normal[1];
                D_801033E4.z += r->wheel[0].normal[2];
                f = -r->wheel[0].len * D_80095994->f94;
                D_8015E5BC += D_8015E5C4;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = D_80095994->f18 * 1.1f;
                    g = (D_8015E5C4 - f) * (*D_800CF61C)[1][1];
                } else {
                    g = D_8015E5C4 * (*D_800CF61C)[1][1] + f;
                }
                D_80105D88.x += g * D_80095994->f34;
                D_80105D88.z -= g * D_80095994->f44;
            } else {
                a = D_8015E5C4 - D_80095994->f18 * 1.1f;
                D_80090400[0] += a;
                g = a * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f34;
                D_80105D90 -= g * 0.5f * D_80095994->f44;
            }
            if (D_80101D64->flags & 0x80000000) {
                D_801033E4.x += D_80101D64->normal[0];
                D_801033E4.y += D_80101D64->normal[1];
                D_801033E4.z += D_80101D64->normal[2];
                f = -D_80101D64->len * D_80095994->f94;
                D_8015E5BC += D_80103BB4;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = D_80095994->f18 * 1.1f;
                    g = (D_80103BB4 - f) * (*D_800CF61C)[1][1];
                } else {
                    g = D_80103BB4 * (*D_800CF61C)[1][1] + f;
                }
                D_80105D88.x += g * D_80095994->f34;
                D_80105D88.z += g * D_80095994->f44;
            } else {
                c = D_80103BB4 - D_80095994->f18 * 1.1f;
                D_80090400[0] += c;
                g = c * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f34;
                D_80105D88.z += g * 0.5f * D_80095994->f44;
            }
            D_801033E4.x *= D_80106724;
            D_801033E4.y *= D_80106724;
            D_801033E4.z *= D_80106724;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * D_80095994->f18 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*D_801038A8)[1][1];
            }
            g = -D_80096A3C + 2.0f * D_80095994->f18 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += D_8015E5BC * D_801033E8;
        } else {
            D_80094964 = 2.0f * D_80095994->f18 * 1.1f;
            b = D_80096A3C - D_80094964;
            D_80090400[0] += b;
            if (D_80094B48 != 0) {
                g = b * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f3C;
            } else {
                g = -D_80094964 * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f34;
            }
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
            D_80094964 = 0.0f;
            D_8015E5BC = 0.0f;
            if (r->wheel[2].flags & 0x80000000) {
                D_801033E4.x += r->wheel[2].normal[0];
                D_801033E4.y += r->wheel[2].normal[1];
                D_801033E4.z += r->wheel[2].normal[2];
                f = -r->wheel[2].len * D_80095994->fA0;
                D_8015E5BC += D_8010336C;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = D_80095994->f24 * 1.1f;
                    g = (D_8010336C - f) * (*D_800CF61C)[1][1];
                } else {
                    g = D_8010336C * (*D_800CF61C)[1][1] + f;
                }
                D_80105D88.x += g * D_80095994->f38;
                D_80105D88.z -= g * 0.5f * D_80095994->f4C;
            } else {
                a = D_8010336C - D_80095994->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f38;
                D_80105D88.z -= g * D_80095994->f4C;
            }
            if (D_80101D64->flags & 0x80000000) {
                D_801033E4.x += D_80101D64->normal[0];
                D_801033E4.y += D_80101D64->normal[1];
                D_801033E4.z += D_80101D64->normal[2];
                f = -D_80101D64->len * D_80095994->fA0;
                D_8015E5BC += D_8009709C;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = D_80095994->f24 * 1.1f;
                    g = (D_8009709C - f) * (*D_800CF61C)[1][1];
                } else {
                    g = D_8009709C * (*D_800CF61C)[1][1] + f;
                }
                D_80105D88.x += g * D_80095994->f38;
                D_80105D88.z += g * 0.5f * D_80095994->f4C;
            } else {
                a = D_8009709C - D_80095994->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f38;
                D_80105D88.z += g * D_80095994->f4C;
            }
            D_801033E4.x *= D_800970D8;
            D_801033E4.y *= D_800970D8;
            D_801033E4.z *= D_800970D8;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * D_80095994->f24 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*D_801038A8)[1][1];
            }
            g = -D_800903B8 + 2.0f * D_80095994->f24 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += D_8015E5BC * D_801033E8;
        } else {
            D_80094964 = 2.0f * D_80095994->f24 * 1.1f;
            b = D_800903B8 - D_80094964;
            D_80090400[0] += b;
            if (D_80094B48 != 0) {
                g = b * (*D_800CF61C)[1][1];
                D_80105D88.x -= g * D_80095994->f3C;
            } else {
                g = -D_80094964 * (*D_800CF61C)[1][1];
                D_80105D88.x += g * D_80095994->f38;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        r->accel[1] = D_80090400[0] * func_80042A30(D_8012C488);
        r->vel[1] += D_80105EA8 * r->accel[1];
        r->angaccel[0] = D_80105D88.x * D_80095994->f6C;
        r->angaccel[2] = D_80105D88.z * D_80095994->f7C;
        r->angvel[0] += D_80105EA8 * r->angaccel[0];
        r->angvel[2] += D_80105EA8 * r->angaccel[2];

        /* Ground friction. */
        if (D_80094B48 != 0) {
            if ((r->wheel[0].flags & 0x80000000 || r->wheel[1].flags & 0x80000000)
                && (r->wheel[2].flags & 0x80000000 || r->wheel[3].flags & 0x80000000)) {
                D_80097090.x = r->vel[0] * (*D_800CF61C)[0][0] + r->vel[1] * (*D_800CF61C)[0][1] + r->vel[2] * (*D_800CF61C)[0][2];
                D_80097090.y = r->vel[0] * (*D_800CF61C)[1][0] + r->vel[1] * (*D_800CF61C)[1][1] + r->vel[2] * (*D_800CF61C)[1][2];
                D_80097090.z = r->vel[0] * (*D_800CF61C)[2][0] + r->vel[1] * (*D_800CF61C)[2][1] + r->vel[2] * (*D_800CF61C)[2][2];
                if (D_80097090.y < 0.0f) {
                    if (D_8009047C == 2) {
                        a = D_80095994->f98 * D_80095994->f98;
                    } else {
                        a = D_80095994->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA4 * D_80095994->fA4;
                    } else {
                        a *= D_80095994->fA4;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = D_80095994->f9C * D_80095994->f9C;
                    } else {
                        a = D_80095994->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA8 * D_80095994->fA8;
                    } else {
                        a *= D_80095994->fA8;
                    }
                }
                D_80097090.y *= a;
                r->vel[1] = D_80097090.x * (*D_801038A8)[1][0] + D_80097090.y * (*D_801038A8)[1][1] + D_80097090.z * (*D_801038A8)[1][2];
                if (r->angvel[0] > 0.0f) {
                    if (D_8009047C == 2) {
                        a = D_80095994->f9C * D_80095994->f9C;
                    } else {
                        a = D_80095994->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA4 * D_80095994->fA4;
                    } else {
                        a *= D_80095994->fA4;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = D_80095994->f98 * D_80095994->f98;
                    } else {
                        a = D_80095994->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA8 * D_80095994->fA8;
                    } else {
                        a *= D_80095994->fA8;
                    }
                }
                r->angvel[0] *= a;
                if (r->angvel[2] > 0.0f) {
                    if (D_8009047C == 2) {
                        a = D_80095994->f9C * D_80095994->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = D_80095994->f98;
                    } else {
                        a = D_80095994->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA8 * D_80095994->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= D_80095994->fA4;
                    } else {
                        a *= D_80095994->fA8;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = D_80095994->f9C * D_80095994->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = D_80095994->f9C;
                    } else {
                        a = D_80095994->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= D_80095994->fA8 * D_80095994->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= D_80095994->fA8;
                    } else {
                        a *= D_80095994->fA4;
                    }
                }
                r->angvel[2] *= a;
            } else {
                if (r->wheel[0].flags & 0x80000000) {
                    if (r->angvel[0] < 0.0f) {
                        r->angvel[0] *= D_80095994->f98;
                    }
                    if (r->angvel[2] > 0.0f) {
                        r->angvel[2] *= D_80095994->f98;
                    }
                }
                if (r->wheel[1].flags & 0x80000000) {
                    if (r->angvel[0] < 0.0f) {
                        r->angvel[0] *= D_80095994->f98;
                    }
                    if (r->angvel[2] < 0.0f) {
                        r->angvel[2] *= D_80095994->f98;
                    }
                }
                if (r->wheel[2].flags & 0x80000000) {
                    if (r->angvel[0] > 0.0f) {
                        r->angvel[0] *= D_80095994->f98;
                    }
                    if (r->angvel[2] > 0.0f) {
                        r->angvel[2] *= D_80095994->f98;
                    }
                }
                if (r->wheel[3].flags & 0x80000000) {
                    if (r->angvel[0] > 0.0f) {
                        r->angvel[0] *= D_80095994->f98;
                    }
                    if (r->angvel[2] < 0.0f) {
                        r->angvel[2] *= D_80095994->f98;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = r->angvel[0];
        f = r->angvel[2];
        g = r->vel[0] * (*D_800CF61C)[1][0] + r->vel[1] * (*D_800CF61C)[1][1] + r->vel[2] * (*D_800CF61C)[1][2];

        D_800920C4 = &r->wheel[0];
        D_80094964 = a * D_8015E630->frontZ - f * D_800920C4->x + g;
        D_800920C4->len += D_80105EA8 * (D_80094964 - D_800920C4->f18);
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
        }
        if (D_800920C4->len > D_80095994->f08) {
            D_800920C4->len = D_80095994->f08;
        }
        D_800920C4->y = D_80095994->f00 - D_800920C4->len;

        D_800920C4 = &r->wheel[1];
        D_80094964 = a * D_8015E630->frontZ - f * D_800920C4->x + g;
        D_800920C4->len += D_80105EA8 * (D_80094964 - D_800920C4->f18);
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->len < D_80095994->f04) {
            D_800920C4->len = D_80095994->f04;
        }
        if (D_800920C4->len > D_80095994->f08) {
            D_800920C4->len = D_80095994->f08;
        }
        D_800920C4->y = D_80095994->f00 - D_800920C4->len;

        D_800920C4 = &r->wheel[2];
        D_80094964 = a * D_8015E630->rearZ - f * D_800920C4->x + g;
        D_800920C4->len += D_80105EA8 * (D_80094964 - D_800920C4->f18);
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->len < D_80095994->f10) {
            D_800920C4->len = D_80095994->f10;
        }
        if (D_800920C4->len > D_80095994->f14) {
            D_800920C4->len = D_80095994->f14;
        }
        D_800920C4->y = D_80095994->f0C - D_800920C4->len;

        D_800920C4 = &r->wheel[3];
        D_80094964 = a * D_8015E630->rearZ - f * D_800920C4->x + g;
        D_800920C4->len += D_80105EA8 * (D_80094964 - D_800920C4->f18);
        D_800920C4->f18 = D_80094964;
        if (D_800920C4->len < D_80095994->f10) {
            D_800920C4->len = D_80095994->f10;
        }
        if (D_800920C4->len > D_80095994->f14) {
            D_800920C4->len = D_80095994->f14;
        }
        D_800920C4->y = D_80095994->f0C - D_800920C4->len;

        /* Orientation. */
        r->angle[0] += D_80105EA8 * r->angvel[0] * 2.1474836e9f * 0.31830987f;
        r->angle[2] += D_80105EA8 * r->angvel[2] * 2.1474836e9f * 0.31830987f;
        D_8015E630->angle[0] = func_8002837C(&r->angle[0]);
        D_8015E630->angle[1] = func_8002837C(&r->angle[1]);
        D_8015E630->angle[2] = func_8002837C(&r->angle[2]);
        r->pos[1] += r->vel[1];
        func_80042E70(D_8015E630->angle, r->pos, D_801038A8, D_800CF61C);
        D_8007F8D0[r->id] = D_801038A8;
        D_8007F8D4[r->id] = D_800CF61C;

        /* Wheel positions in world space. */
        e = (*D_801038A8)[0][2] * D_8015E630->frontZ + r->pos[0];
        r->wheel[0].pos[0] = (*D_801038A8)[0][0] * r->wheel[0].x + (*D_801038A8)[0][1] * (r->wheel[0].y - D_8015E630->frontY) + e;
        r->wheel[1].pos[0] = (*D_801038A8)[0][0] * r->wheel[1].x + (*D_801038A8)[0][1] * (r->wheel[1].y - D_8015E630->frontY) + e;
        e = (*D_801038A8)[1][2] * D_8015E630->frontZ + r->pos[1];
        r->wheel[0].pos[1] = (*D_801038A8)[1][0] * r->wheel[0].x + (*D_801038A8)[1][1] * (r->wheel[0].y - D_8015E630->frontY) + e;
        r->wheel[1].pos[1] = (*D_801038A8)[1][0] * r->wheel[1].x + (*D_801038A8)[1][1] * (r->wheel[1].y - D_8015E630->frontY) + e;
        e = (*D_801038A8)[2][2] * D_8015E630->frontZ + r->pos[2];
        r->wheel[0].pos[2] = (*D_801038A8)[2][0] * r->wheel[0].x + (*D_801038A8)[2][1] * (r->wheel[0].y - D_8015E630->frontY) + e;
        r->wheel[1].pos[2] = (*D_801038A8)[2][0] * r->wheel[1].x + (*D_801038A8)[2][1] * (r->wheel[1].y - D_8015E630->frontY) + e;
        e = (*D_801038A8)[0][2] * D_8015E630->rearZ + r->pos[0];
        r->wheel[2].pos[0] = (*D_801038A8)[0][0] * r->wheel[2].x + (*D_801038A8)[0][1] * (r->wheel[2].y - D_8015E630->rearY) + e;
        r->wheel[3].pos[0] = (*D_801038A8)[0][0] * r->wheel[3].x + (*D_801038A8)[0][1] * (r->wheel[3].y - D_8015E630->rearY) + e;
        e = (*D_801038A8)[1][2] * D_8015E630->rearZ + r->pos[1];
        r->wheel[2].pos[1] = (*D_801038A8)[1][0] * r->wheel[2].x + (*D_801038A8)[1][1] * (r->wheel[2].y - D_8015E630->rearY) + e;
        r->wheel[3].pos[1] = (*D_801038A8)[1][0] * r->wheel[3].x + (*D_801038A8)[1][1] * (r->wheel[3].y - D_8015E630->rearY) + e;
        e = (*D_801038A8)[2][2] * D_8015E630->rearZ + r->pos[2];
        r->wheel[2].pos[2] = (*D_801038A8)[2][0] * r->wheel[2].x + (*D_801038A8)[2][1] * (r->wheel[2].y - D_8015E630->rearY) + e;
        r->wheel[3].pos[2] = (*D_801038A8)[2][0] * r->wheel[3].x + (*D_801038A8)[2][1] * (r->wheel[3].y - D_8015E630->rearY) + e;

        if (i == D_80105FFC) {
            func_8003D0A0(&r->wheel[0]);
        } else {
            func_8003D9B4(&r->wheel[0]);
        }
    }
    func_80018848(r, D_8015E630);
}
