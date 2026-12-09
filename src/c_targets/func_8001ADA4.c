/* Racer ground-physics step (9,708 bytes). Matching notes:
 * - i is both the wheel-count loop index and the sub-step counter (s5).
 * - Per-wheel flag shift through a u32 temp (k = (flags & 0x80000000) >> 1).
 * - The per-step counter resets go in counter order (B48, 47C, C2D8).
 * - D_80090400 is an array; D_80097090 is a Vec3f; D_80105D90 and
 *   D_801033E8 are read through their own symbols in one spot each.
 * - Second axle block: `c = p->f30; c *= p->f48; f = c * cos;` -- the
 *   reassignment of c drops the f30 load from CSE, so the later
 *   `f = p->f30 * p->f50 * cos` reloads it as retail does; f is reused for
 *   both axle products.
 * - All four suspension heights use frontZ (retail reads 0x6C for the
 *   rear wheels as well). */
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

extern void RacerSyncBody(Racer *, Body *);
extern void RacerCheckFullInput(Racer *);
extern s32 MathAngleFromFloat(float *);
extern void WheelFindGround(Wheel *);
extern void WheelReprojectPlane(Wheel *);
extern float AngleSinCosLerp(s32, float *);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, Mtx34 *, Mtx34 *);

extern float D_8006D188;
extern float gReciprocals[];
extern Mtx34 *gRacerMatrices;
extern Mtx34 *gRacerInvMtx;
extern Mtx34 **gRacerMtxPtrs;
extern Mtx34 **gRacerInvMtxPtrs;
extern float D_80087508;
extern float D_80088164;
extern float D_800903B8;
extern float D_80090400[];
extern s32 D_8009047C;
extern Wheel *gCurWheel;
extern float D_80094964;
extern s32 D_80094B48;
extern Params *gCurRacerParams;
extern float D_800959A4;
extern float D_80096328;
extern float D_80096A3C;
extern s32 D_80096A9C;
extern Vec3f D_80097090;
extern float D_8009709C;
extern float D_800970D8;
extern Mtx34 *gCurRacerInvMtx;
extern float D_80100108;
extern float D_80100120;
extern float D_801001F0;
extern Wheel *gCurWheelPair;
extern float D_80101D68;
extern float D_80101F80;
extern float D_801021B0;
extern float D_801021B4;
extern float D_8010336C;
extern Vec3f D_801033E4;
extern float D_801033E8;
extern Mtx34 *gCurRacerMtx;
extern float D_80103BB4;
extern Vec3f D_80105D88;
extern float D_80105D90;
extern s32 D_80105D94;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float D_80106724;
extern s32 D_8012C258;
extern s32 D_8012C2D8;
extern float D_8012C488;
extern float D_8015E5BC;
extern float D_8015E5C4;
extern Body *gCurRacerBody;

/* Racer physics step on the ground: gPhysicsSubsteps sub-steps of wheel contact,
   engine, axle forces, friction, suspension and orientation. */
void RacerPhysicsPreRace(Racer *r)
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
    gCurRacerParams = r->params;
    gCurRacerBody = r->body;
    for (i = 0; i < 4; i++) {
        gCurWheel = &r->wheel[i];
        if (gCurWheel->flags & 0x80000000) {
            D_80094B48++;
            if (i < 2) {
                D_8009047C++;
            } else {
                D_8012C2D8++;
            }
        }
    }
    gCurRacerMtx = &gRacerMatrices[r->id];
    gCurRacerInvMtx = &gRacerInvMtx[r->id];
    RacerCheckFullInput(r);
    for (i = gPhysicsSubsteps; i > 0; i--) {
        r->unk114 = r->unk20 * gCurRacerParams->f54 * 4.0f;
        r->flags |= 0x10000;
        gCurWheel = &r->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_8012C258 = D_80094B48;
        D_80094B48 = 0;
        D_80105D94 = D_8009047C;
        D_8009047C = 0;
        D_80096A9C = D_8012C2D8;
        D_8012C2D8 = 0;
        D_80094964 = gCurWheel->len * gCurRacerParams->f94 - gCurRacerParams->f18 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f18);
        if (a > 0.0f) {
            a *= gCurRacerParams->f98;
        } else {
            a *= gCurRacerParams->f9C;
        }
        gCurWheel->f18 += a;
        if (gCurWheel->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->ground;
        if (gCurWheel->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->pos[1] - g;
            gCurWheel->len += a;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if (gCurWheel->len < gCurRacerParams->f04) {
                gCurWheel->flags |= 2;
                if (r->angvel[0] < 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] > 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                gCurWheel->len = gCurRacerParams->f04;
            } else {
                gCurWheel->flags &= ~2;
            }
            D_80094B48++;
            D_8009047C++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->len * gCurRacerParams->f94 - gCurRacerParams->f18 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f18);
        if (a > 0.0f) {
            a *= gCurRacerParams->f98;
        } else {
            a *= gCurRacerParams->f9C;
        }
        gCurWheel->f18 += a;
        if (gCurWheel->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->ground;
        if (gCurWheel->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->pos[1] - g;
            gCurWheel->len += a;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if (gCurWheel->len < gCurRacerParams->f04) {
                gCurWheel->flags |= 2;
                if (r->angvel[0] < 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] < 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                gCurWheel->len = gCurRacerParams->f04;
            } else {
                gCurWheel->flags &= ~2;
            }
            D_80094B48++;
            D_8009047C++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->len * gCurRacerParams->fA0 - gCurRacerParams->f24 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f24);
        if (a > 0.0f) {
            a *= gCurRacerParams->fA4;
        } else {
            a *= gCurRacerParams->fA8;
        }
        gCurWheel->f18 += a;
        if (gCurWheel->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->ground;
        if (gCurWheel->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->pos[1] - g;
            gCurWheel->len += a;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if (gCurWheel->len < gCurRacerParams->f10) {
                gCurWheel->flags |= 2;
                if (r->angvel[0] > 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] > 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                gCurWheel->len = gCurRacerParams->f10;
            } else {
                gCurWheel->flags &= ~2;
            }
            D_80094B48++;
            D_8012C2D8++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->len * gCurRacerParams->fA0 - gCurRacerParams->f24 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f24);
        if (a > 0.0f) {
            a *= gCurRacerParams->fA4;
        } else {
            a *= gCurRacerParams->fA8;
        }
        gCurWheel->f18 += a;
        if (gCurWheel->surface & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->ground;
        if (gCurWheel->pos[1] <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->pos[1] - g;
            gCurWheel->len += a;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if (gCurWheel->len < gCurRacerParams->f10) {
                gCurWheel->flags |= 2;
                if (r->angvel[0] > 0.0f) {
                    r->angvel[0] = 0.0f;
                }
                if (r->angvel[2] < 0.0f) {
                    r->angvel[2] = 0.0f;
                }
                gCurWheel->len = gCurRacerParams->f10;
            } else {
                gCurWheel->flags &= ~2;
            }
            D_80094B48++;
            D_8012C2D8++;
            gCurWheel->flags |= 0x80000000;
        }

        if (D_80094B48 != 0) {
            D_80101D68 = gReciprocals[D_80094B48];
            D_80106724 = gReciprocals[D_8009047C];
            D_800970D8 = gReciprocals[D_8012C2D8];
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
        D_80100108 = AngleSinCosLerp(gCurRacerBody->angle[0], &D_801001F0);
        D_8015E5BC = -gCurRacerParams->f64 * 1.1f;
        a = r->rpm * 0.2f * 0.000125f;
        D_80096A3C = D_8015E5BC * ((-gCurRacerParams->f38 * D_801001F0 - gCurRacerParams->f30 * D_80100108) * gCurRacerParams->f40 - a);
        D_800903B8 = D_8015E5BC * ((gCurRacerParams->f34 * D_801001F0 + gCurRacerParams->f30 * D_80100108) * gCurRacerParams->f40 + a);
        if (D_80096A3C > 0.0f) {
            D_80096A3C = 0.0f;
        }
        if (D_800903B8 > 0.0f) {
            D_800903B8 = 0.0f;
        }
        D_801021B0 = -D_80096A3C * 0.91f;
        D_801021B4 = -D_800903B8 * 0.91f;
        D_80100108 = AngleSinCosLerp(gCurRacerBody->angle[2], &D_801001F0);
        c = gCurRacerParams->f30;
        c *= gCurRacerParams->f48;
        f = c * D_80100108;
        d = D_801001F0 * 0.5f;
        D_8015E5C4 = D_80096A3C * (d + f);
        D_80103BB4 = D_80096A3C * (d - f);
        f = gCurRacerParams->f30 * gCurRacerParams->f50 * D_80100108;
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
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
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
                f = -r->wheel[0].len * gCurRacerParams->f94;
                D_8015E5BC += D_8015E5C4;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f18 * 1.1f;
                    g = (D_8015E5C4 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = D_8015E5C4 * (*gCurRacerInvMtx)[1][1] + f;
                }
                D_80105D88.x += g * gCurRacerParams->f34;
                D_80105D88.z -= g * gCurRacerParams->f44;
            } else {
                a = D_8015E5C4 - gCurRacerParams->f18 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f34;
                D_80105D90 -= g * 0.5f * gCurRacerParams->f44;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                D_801033E4.x += gCurWheelPair->normal[0];
                D_801033E4.y += gCurWheelPair->normal[1];
                D_801033E4.z += gCurWheelPair->normal[2];
                f = -gCurWheelPair->len * gCurRacerParams->f94;
                D_8015E5BC += D_80103BB4;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f18 * 1.1f;
                    g = (D_80103BB4 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = D_80103BB4 * (*gCurRacerInvMtx)[1][1] + f;
                }
                D_80105D88.x += g * gCurRacerParams->f34;
                D_80105D88.z += g * gCurRacerParams->f44;
            } else {
                a = D_80103BB4 - gCurRacerParams->f18 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f34;
                D_80105D88.z += g * 0.5f * gCurRacerParams->f44;
            }
            D_801033E4.x *= D_80106724;
            D_801033E4.y *= D_80106724;
            D_801033E4.z *= D_80106724;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->f18 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*gCurRacerMtx)[1][1];
            }
            g = -D_80096A3C + 2.0f * gCurRacerParams->f18 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += D_8015E5BC * D_801033E8;
        } else {
            D_80094964 = 2.0f * gCurRacerParams->f18 * 1.1f;
            b = D_80096A3C - D_80094964;
            D_80090400[0] += b;
            if (D_80094B48 != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f3C;
            } else {
                g = -D_80094964 * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f34;
            }
        }

        /* Rear axle. */
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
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
                f = -r->wheel[2].len * gCurRacerParams->fA0;
                D_8015E5BC += D_8010336C;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f24 * 1.1f;
                    g = (D_8010336C - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = D_8010336C * (*gCurRacerInvMtx)[1][1] + f;
                }
                D_80105D88.x += g * gCurRacerParams->f38;
                D_80105D88.z -= g * 0.5f * gCurRacerParams->f4C;
            } else {
                a = D_8010336C - gCurRacerParams->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f38;
                D_80105D88.z -= g * gCurRacerParams->f4C;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                D_801033E4.x += gCurWheelPair->normal[0];
                D_801033E4.y += gCurWheelPair->normal[1];
                D_801033E4.z += gCurWheelPair->normal[2];
                f = -gCurWheelPair->len * gCurRacerParams->fA0;
                D_8015E5BC += D_8009709C;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f24 * 1.1f;
                    g = (D_8009709C - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = D_8009709C * (*gCurRacerInvMtx)[1][1] + f;
                }
                D_80105D88.x += g * gCurRacerParams->f38;
                D_80105D88.z += g * 0.5f * gCurRacerParams->f4C;
            } else {
                a = D_8009709C - gCurRacerParams->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f38;
                D_80105D88.z += g * gCurRacerParams->f4C;
            }
            D_801033E4.x *= D_800970D8;
            D_801033E4.y *= D_800970D8;
            D_801033E4.z *= D_800970D8;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->f24 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*gCurRacerMtx)[1][1];
            }
            g = -D_800903B8 + 2.0f * gCurRacerParams->f24 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += D_8015E5BC * D_801033E8;
        } else {
            D_80094964 = 2.0f * gCurRacerParams->f24 * 1.1f;
            b = D_800903B8 - D_80094964;
            D_80090400[0] += b;
            if (D_80094B48 != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x -= g * gCurRacerParams->f3C;
            } else {
                g = -D_80094964 * (*gCurRacerInvMtx)[1][1];
                D_80105D88.x += g * gCurRacerParams->f38;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        r->accel[1] = D_80090400[0] * FloatRecipSafe(D_8012C488);
        r->vel[1] += gPhysicsStep * r->accel[1];
        r->angaccel[0] = D_80105D88.x * gCurRacerParams->f6C;
        r->angaccel[2] = D_80105D88.z * gCurRacerParams->f7C;
        r->angvel[0] += gPhysicsStep * r->angaccel[0];
        r->angvel[2] += gPhysicsStep * r->angaccel[2];

        /* Ground friction. */
        if (D_80094B48 != 0) {
            if ((r->wheel[0].flags & 0x80000000 || r->wheel[1].flags & 0x80000000)
                && (r->wheel[2].flags & 0x80000000 || r->wheel[3].flags & 0x80000000)) {
                D_80097090.x = r->vel[0] * (*gCurRacerInvMtx)[0][0] + r->vel[1] * (*gCurRacerInvMtx)[0][1] + r->vel[2] * (*gCurRacerInvMtx)[0][2];
                D_80097090.y = r->vel[0] * (*gCurRacerInvMtx)[1][0] + r->vel[1] * (*gCurRacerInvMtx)[1][1] + r->vel[2] * (*gCurRacerInvMtx)[1][2];
                D_80097090.z = r->vel[0] * (*gCurRacerInvMtx)[2][0] + r->vel[1] * (*gCurRacerInvMtx)[2][1] + r->vel[2] * (*gCurRacerInvMtx)[2][2];
                if (D_80097090.y < 0.0f) {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f98 * gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                }
                D_80097090.y *= a;
                r->vel[1] = D_80097090.x * (*gCurRacerMtx)[1][0] + D_80097090.y * (*gCurRacerMtx)[1][1] + D_80097090.z * (*gCurRacerMtx)[1][2];
                if (r->angvel[0] > 0.0f) {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f98 * gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                }
                r->angvel[0] *= a;
                if (r->angvel[2] > 0.0f) {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                } else {
                    if (D_8009047C == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (D_8012C2D8 == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                }
                r->angvel[2] *= a;
            } else {
                if (r->wheel[0].flags & 0x80000000) {
                    if (r->angvel[0] < 0.0f) {
                        r->angvel[0] *= gCurRacerParams->f98;
                    }
                    if (r->angvel[2] > 0.0f) {
                        r->angvel[2] *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[1].flags & 0x80000000) {
                    if (r->angvel[0] < 0.0f) {
                        r->angvel[0] *= gCurRacerParams->f98;
                    }
                    if (r->angvel[2] < 0.0f) {
                        r->angvel[2] *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[2].flags & 0x80000000) {
                    if (r->angvel[0] > 0.0f) {
                        r->angvel[0] *= gCurRacerParams->f98;
                    }
                    if (r->angvel[2] > 0.0f) {
                        r->angvel[2] *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[3].flags & 0x80000000) {
                    if (r->angvel[0] > 0.0f) {
                        r->angvel[0] *= gCurRacerParams->f98;
                    }
                    if (r->angvel[2] < 0.0f) {
                        r->angvel[2] *= gCurRacerParams->f98;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = r->angvel[0];
        f = r->angvel[2];
        g = r->vel[0] * (*gCurRacerInvMtx)[1][0] + r->vel[1] * (*gCurRacerInvMtx)[1][1] + r->vel[2] * (*gCurRacerInvMtx)[1][2];

        gCurWheel = &r->wheel[0];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->x + g;
        gCurWheel->len += gPhysicsStep * (D_80094964 - gCurWheel->f18);
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->len < gCurRacerParams->f04) {
            gCurWheel->len = gCurRacerParams->f04;
        }
        if (gCurWheel->len > gCurRacerParams->f08) {
            gCurWheel->len = gCurRacerParams->f08;
        }
        gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;

        gCurWheel = &r->wheel[1];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->x + g;
        gCurWheel->len += gPhysicsStep * (D_80094964 - gCurWheel->f18);
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->len < gCurRacerParams->f04) {
            gCurWheel->len = gCurRacerParams->f04;
        }
        if (gCurWheel->len > gCurRacerParams->f08) {
            gCurWheel->len = gCurRacerParams->f08;
        }
        gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;

        gCurWheel = &r->wheel[2];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->x + g;
        gCurWheel->len += gPhysicsStep * (D_80094964 - gCurWheel->f18);
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->len < gCurRacerParams->f10) {
            gCurWheel->len = gCurRacerParams->f10;
        }
        if (gCurWheel->len > gCurRacerParams->f14) {
            gCurWheel->len = gCurRacerParams->f14;
        }
        gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;

        gCurWheel = &r->wheel[3];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->x + g;
        gCurWheel->len += gPhysicsStep * (D_80094964 - gCurWheel->f18);
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->len < gCurRacerParams->f10) {
            gCurWheel->len = gCurRacerParams->f10;
        }
        if (gCurWheel->len > gCurRacerParams->f14) {
            gCurWheel->len = gCurRacerParams->f14;
        }
        gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;

        /* Orientation. */
        r->angle[0] += gPhysicsStep * r->angvel[0] * 2.1474836e9f * 0.31830987f;
        r->angle[2] += gPhysicsStep * r->angvel[2] * 2.1474836e9f * 0.31830987f;
        gCurRacerBody->angle[0] = MathAngleFromFloat(&r->angle[0]);
        gCurRacerBody->angle[1] = MathAngleFromFloat(&r->angle[1]);
        gCurRacerBody->angle[2] = MathAngleFromFloat(&r->angle[2]);
        r->pos[1] += r->vel[1];
        MtxEulerTransAndInv(gCurRacerBody->angle, r->pos, gCurRacerMtx, gCurRacerInvMtx);
        gRacerMtxPtrs[r->id] = gCurRacerMtx;
        gRacerInvMtxPtrs[r->id] = gCurRacerInvMtx;

        /* Wheel positions in world space. */
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->frontZ + r->pos[0];
        r->wheel[0].pos[0] = (*gCurRacerMtx)[0][0] * r->wheel[0].x + (*gCurRacerMtx)[0][1] * (r->wheel[0].y - gCurRacerBody->frontY) + e;
        r->wheel[1].pos[0] = (*gCurRacerMtx)[0][0] * r->wheel[1].x + (*gCurRacerMtx)[0][1] * (r->wheel[1].y - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->frontZ + r->pos[1];
        r->wheel[0].pos[1] = (*gCurRacerMtx)[1][0] * r->wheel[0].x + (*gCurRacerMtx)[1][1] * (r->wheel[0].y - gCurRacerBody->frontY) + e;
        r->wheel[1].pos[1] = (*gCurRacerMtx)[1][0] * r->wheel[1].x + (*gCurRacerMtx)[1][1] * (r->wheel[1].y - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->frontZ + r->pos[2];
        r->wheel[0].pos[2] = (*gCurRacerMtx)[2][0] * r->wheel[0].x + (*gCurRacerMtx)[2][1] * (r->wheel[0].y - gCurRacerBody->frontY) + e;
        r->wheel[1].pos[2] = (*gCurRacerMtx)[2][0] * r->wheel[1].x + (*gCurRacerMtx)[2][1] * (r->wheel[1].y - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->rearZ + r->pos[0];
        r->wheel[2].pos[0] = (*gCurRacerMtx)[0][0] * r->wheel[2].x + (*gCurRacerMtx)[0][1] * (r->wheel[2].y - gCurRacerBody->rearY) + e;
        r->wheel[3].pos[0] = (*gCurRacerMtx)[0][0] * r->wheel[3].x + (*gCurRacerMtx)[0][1] * (r->wheel[3].y - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->rearZ + r->pos[1];
        r->wheel[2].pos[1] = (*gCurRacerMtx)[1][0] * r->wheel[2].x + (*gCurRacerMtx)[1][1] * (r->wheel[2].y - gCurRacerBody->rearY) + e;
        r->wheel[3].pos[1] = (*gCurRacerMtx)[1][0] * r->wheel[3].x + (*gCurRacerMtx)[1][1] * (r->wheel[3].y - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->rearZ + r->pos[2];
        r->wheel[2].pos[2] = (*gCurRacerMtx)[2][0] * r->wheel[2].x + (*gCurRacerMtx)[2][1] * (r->wheel[2].y - gCurRacerBody->rearY) + e;
        r->wheel[3].pos[2] = (*gCurRacerMtx)[2][0] * r->wheel[3].x + (*gCurRacerMtx)[2][1] * (r->wheel[3].y - gCurRacerBody->rearY) + e;

        if (i == gPhysicsSubsteps) {
            WheelFindGround(&r->wheel[0]);
        } else {
            WheelReprojectPlane(&r->wheel[0]);
        }
    }
    RacerSyncBody(r, gCurRacerBody);
}
