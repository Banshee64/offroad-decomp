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
#include "offroad_scene.h"

typedef float Mtx34[3][4];

struct RacerParams {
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
};
typedef struct RacerParams Params;

typedef struct {
    float x, y, z;
} Vec3f;

extern void RacerSyncBody(Racer *, RacerBody *);
extern void RacerCheckFullInput(Racer *);
extern s32 MathAngleFromFloat(float *);
extern void WheelFindGround(RacerWheel *);
extern void WheelReprojectPlane(RacerWheel *);
extern float AngleSinCosLerp(s32, float *);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, Mtx34 *, Mtx34 *);

extern float gIdleRpm;
extern float gReciprocals[];
extern Mtx34 *gRacerMatrices;
extern Mtx34 *gRacerInvMtx;
extern Mtx34 **gRacerMtxPtrs;
extern Mtx34 **gRacerInvMtxPtrs;
extern float gFltMaxPreRace;
extern float gPreRaceRpmDelta;
extern float D_800903B8;
extern float D_80090400[];
extern s32 gFrontWheelsDown;
extern RacerWheel *gCurWheel;
extern float D_80094964;
extern s32 gWheelsDown;
extern Params *gCurRacerParams;
extern float gWheel1GripLoad;
extern float gWheel2GripLoad;
extern float gFrontAxleBaseLoad;
extern s32 gRearWheelsDownPrev;
extern Vec3f D_80097090;
extern float gWheel3Load;
extern float gRearWheelsDownRecip;
extern Mtx34 *gCurRacerInvMtx;
extern float gPhysSin;
extern float gWheel0GripLoad;
extern float gPhysCos;
extern RacerWheel *gCurWheelPair;
extern float gInvContacts;
extern float gWheelForce3;
extern float gFrontAxleForce;
extern float gRearAxleForce;
extern float gWheelLoad2;
extern Vec3f gRacerGroundNormal;
extern float D_801033E8;
extern Mtx34 *gCurRacerMtx;
extern float gWheelLoad1;
extern Vec3f gBodyTorque;
extern float D_80105D90;
extern s32 gPrevFrontContacts;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float gInvFrontContacts;
extern s32 gPrevContacts;
extern s32 gRearContacts;
extern float gTotalAxleForce;
extern float gTotalWheelLoad;
extern float gWheelLoad0;
extern RacerBody *gCurRacerBody;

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

    gWheelsDown = 0;
    gFrontWheelsDown = 0;
    gRearContacts = 0;
    gCurRacerParams = r->params;
    gCurRacerBody = r->body;
    for (i = 0; i < 4; i++) {
        gCurWheel = &r->wheel[i];
        if (gCurWheel->flags & 0x80000000) {
            gWheelsDown++;
            if (i < 2) {
                gFrontWheelsDown++;
            } else {
                gRearContacts++;
            }
        }
    }
    gCurRacerMtx = &gRacerMatrices[r->index];
    gCurRacerInvMtx = &gRacerInvMtx[r->index];
    RacerCheckFullInput(r);
    for (i = gPhysicsSubsteps; i > 0; i--) {
        r->steerAngle = r->steer * gCurRacerParams->f54 * 4.0f;
        r->flags |= 0x10000;
        gCurWheel = &r->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gPrevContacts = gWheelsDown;
        gWheelsDown = 0;
        gPrevFrontContacts = gFrontWheelsDown;
        gFrontWheelsDown = 0;
        gRearWheelsDownPrev = gRearContacts;
        gRearContacts = 0;
        D_80094964 = gCurWheel->suspLen * gCurRacerParams->f94 - gCurRacerParams->f18 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f18);
        if (a > 0.0f) {
            a *= gCurRacerParams->f98;
        } else {
            a *= gCurRacerParams->f9C;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->f04) {
                gCurWheel->flags |= 2;
                if (r->angVel.x < 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z > 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->f04;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->suspLen * gCurRacerParams->f94 - gCurRacerParams->f18 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f18);
        if (a > 0.0f) {
            a *= gCurRacerParams->f98;
        } else {
            a *= gCurRacerParams->f9C;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->f04) {
                gCurWheel->flags |= 2;
                if (r->angVel.x < 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z < 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->f04;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->suspLen * gCurRacerParams->fA0 - gCurRacerParams->f24 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f24);
        if (a > 0.0f) {
            a *= gCurRacerParams->fA4;
        } else {
            a *= gCurRacerParams->fA8;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->f10) {
                gCurWheel->flags |= 2;
                if (r->angVel.x > 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z > 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->f10;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gRearContacts++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &r->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        D_80094964 = gCurWheel->suspLen * gCurRacerParams->fA0 - gCurRacerParams->f24 * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = D_80094964 * FloatRecipSafe(gCurRacerParams->f24);
        if (a > 0.0f) {
            a *= gCurRacerParams->fA4;
        } else {
            a *= gCurRacerParams->fA8;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->f10) {
                gCurWheel->flags |= 2;
                if (r->angVel.x > 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z < 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->f10;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gRearContacts++;
            gCurWheel->flags |= 0x80000000;
        }

        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            r->flags |= 0x20000;
            r->airTime++;
            gInvContacts = gFltMaxPreRace;
            gInvFrontContacts = gFltMaxPreRace;
            gRearWheelsDownRecip = gFltMaxPreRace;
        }

        /* Engine speed. */
        gPreRaceRpmDelta = r->throttle * 8000.0f;
        if (r->flags & 0x400) {
            r->wheelRpm = r->wheelRpm * 0.5f + gPreRaceRpmDelta * 0.5f;
        } else {
            r->wheelRpm = r->wheelRpm * 0.75f + gPreRaceRpmDelta * 0.25f;
        }
        gPreRaceRpmDelta = r->wheelRpm;
        gPreRaceRpmDelta -= r->rpm;
        if (gPreRaceRpmDelta > 0.0f) {
            r->rpm += gPreRaceRpmDelta * 0.125f;
        } else {
            r->rpm += gPreRaceRpmDelta * 0.0625f;
        }
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < gIdleRpm) {
            r->rpm = gIdleRpm;
        }

        /* Axle forces. */
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[0], &gPhysCos);
        gTotalWheelLoad = -gCurRacerParams->f64 * 1.1f;
        a = r->rpm * 0.2f * 0.000125f;
        gFrontAxleBaseLoad = gTotalWheelLoad * ((-gCurRacerParams->f38 * gPhysCos - gCurRacerParams->f30 * gPhysSin) * gCurRacerParams->f40 - a);
        D_800903B8 = gTotalWheelLoad * ((gCurRacerParams->f34 * gPhysCos + gCurRacerParams->f30 * gPhysSin) * gCurRacerParams->f40 + a);
        if (gFrontAxleBaseLoad > 0.0f) {
            gFrontAxleBaseLoad = 0.0f;
        }
        if (D_800903B8 > 0.0f) {
            D_800903B8 = 0.0f;
        }
        gFrontAxleForce = -gFrontAxleBaseLoad * 0.91f;
        gRearAxleForce = -D_800903B8 * 0.91f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[2], &gPhysCos);
        c = gCurRacerParams->f30;
        c *= gCurRacerParams->f48;
        f = c * gPhysSin;
        d = gPhysCos * 0.5f;
        gWheelLoad0 = gFrontAxleBaseLoad * (d + f);
        gWheelLoad1 = gFrontAxleBaseLoad * (d - f);
        f = gCurRacerParams->f30 * gCurRacerParams->f50 * gPhysSin;
        gWheelLoad2 = D_800903B8 * (d + f);
        gWheel3Load = D_800903B8 * (d - f);
        if (gWheelLoad0 > 0.0f) {
            gWheelLoad0 = 0.0f;
        }
        if (gWheelLoad1 > 0.0f) {
            gWheelLoad1 = 0.0f;
        }
        gWheel0GripLoad = -gWheelLoad0 * 0.91f;
        gWheel1GripLoad = -gWheelLoad1 * 0.91f;
        r->wheelLoad[0] = gWheelLoad0;
        r->wheelLoad[1] = gWheelLoad1;
        r->wheelLoad[2] = gWheelLoad2;
        r->wheelLoad[3] = gWheel3Load;
        if (gWheelLoad2 > 0.0f) {
            gWheelLoad2 = 0.0f;
        }
        if (gWheel3Load > 0.0f) {
            gWheel3Load = 0.0f;
        }
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        D_80090400[0] = 0.0f;
        gBodyTorque.x = 0.0f;
        gBodyTorque.z = 0.0f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        D_800903B8 = -gRearAxleForce * 1.1f;

        /* Front axle. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            D_80094964 = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (r->wheel[0].flags & 0x80000000) {
                gRacerGroundNormal.x += r->wheel[0].normal.x;
                gRacerGroundNormal.y += r->wheel[0].normal.y;
                gRacerGroundNormal.z += r->wheel[0].normal.z;
                f = -r->wheel[0].suspLen * gCurRacerParams->f94;
                gTotalWheelLoad += gWheelLoad0;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f18 * 1.1f;
                    g = (gWheelLoad0 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad0 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->f34;
                gBodyTorque.z -= g * gCurRacerParams->f44;
            } else {
                a = gWheelLoad0 - gCurRacerParams->f18 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f34;
                D_80105D90 -= g * 0.5f * gCurRacerParams->f44;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->f94;
                gTotalWheelLoad += gWheelLoad1;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f18 * 1.1f;
                    g = (gWheelLoad1 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad1 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->f34;
                gBodyTorque.z += g * gCurRacerParams->f44;
            } else {
                a = gWheelLoad1 - gCurRacerParams->f18 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f34;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->f44;
            }
            gRacerGroundNormal.x *= gInvFrontContacts;
            gRacerGroundNormal.y *= gInvFrontContacts;
            gRacerGroundNormal.z *= gInvFrontContacts;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->f18 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*gCurRacerMtx)[1][1];
            }
            g = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->f18 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += gTotalWheelLoad * D_801033E8;
        } else {
            D_80094964 = 2.0f * gCurRacerParams->f18 * 1.1f;
            b = gFrontAxleBaseLoad - D_80094964;
            D_80090400[0] += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f3C;
            } else {
                g = -D_80094964 * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f34;
            }
        }

        /* Rear axle. */
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gRearContacts != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            D_80094964 = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (r->wheel[2].flags & 0x80000000) {
                gRacerGroundNormal.x += r->wheel[2].normal.x;
                gRacerGroundNormal.y += r->wheel[2].normal.y;
                gRacerGroundNormal.z += r->wheel[2].normal.z;
                f = -r->wheel[2].suspLen * gCurRacerParams->fA0;
                gTotalWheelLoad += gWheelLoad2;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f24 * 1.1f;
                    g = (gWheelLoad2 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad2 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->f38;
                gBodyTorque.z -= g * 0.5f * gCurRacerParams->f4C;
            } else {
                a = gWheelLoad2 - gCurRacerParams->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f38;
                gBodyTorque.z -= g * gCurRacerParams->f4C;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->fA0;
                gTotalWheelLoad += gWheel3Load;
                D_80094964 += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->f24 * 1.1f;
                    g = (gWheel3Load - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheel3Load * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->f38;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->f4C;
            } else {
                a = gWheel3Load - gCurRacerParams->f24 * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f38;
                gBodyTorque.z += g * gCurRacerParams->f4C;
            }
            gRacerGroundNormal.x *= gRearWheelsDownRecip;
            gRacerGroundNormal.y *= gRearWheelsDownRecip;
            gRacerGroundNormal.z *= gRearWheelsDownRecip;
            if (D_80094964 < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->f24 * 1.1f;
            } else {
                D_80090400[0] += D_80094964 * (*gCurRacerMtx)[1][1];
            }
            g = -D_800903B8 + 2.0f * gCurRacerParams->f24 * 1.1f;
            D_80094964 = g;
            D_80090400[0] += gTotalWheelLoad * D_801033E8;
        } else {
            D_80094964 = 2.0f * gCurRacerParams->f24 * 1.1f;
            b = D_800903B8 - D_80094964;
            D_80090400[0] += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x -= g * gCurRacerParams->f3C;
            } else {
                g = -D_80094964 * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->f38;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        r->accel.y = D_80090400[0] * FloatRecipSafe(gTotalAxleForce);
        r->vel.y += gPhysicsStep * r->accel.y;
        r->angAccel.x = gBodyTorque.x * gCurRacerParams->f6C;
        r->angAccel.z = gBodyTorque.z * gCurRacerParams->f7C;
        r->angVel.x += gPhysicsStep * r->angAccel.x;
        r->angVel.z += gPhysicsStep * r->angAccel.z;

        /* Ground friction. */
        if (gWheelsDown != 0) {
            if ((r->wheel[0].flags & 0x80000000 || r->wheel[1].flags & 0x80000000)
                && (r->wheel[2].flags & 0x80000000 || r->wheel[3].flags & 0x80000000)) {
                D_80097090.x = r->vel.x * (*gCurRacerInvMtx)[0][0] + r->vel.y * (*gCurRacerInvMtx)[0][1] + r->vel.z * (*gCurRacerInvMtx)[0][2];
                D_80097090.y = r->vel.x * (*gCurRacerInvMtx)[1][0] + r->vel.y * (*gCurRacerInvMtx)[1][1] + r->vel.z * (*gCurRacerInvMtx)[1][2];
                D_80097090.z = r->vel.x * (*gCurRacerInvMtx)[2][0] + r->vel.y * (*gCurRacerInvMtx)[2][1] + r->vel.z * (*gCurRacerInvMtx)[2][2];
                if (D_80097090.y < 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f98 * gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                }
                D_80097090.y *= a;
                r->vel.y = D_80097090.x * (*gCurRacerMtx)[1][0] + D_80097090.y * (*gCurRacerMtx)[1][1] + D_80097090.z * (*gCurRacerMtx)[1][2];
                if (r->angVel.x > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f98 * gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                }
                r->angVel.x *= a;
                if (r->angVel.z > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->f98;
                    } else {
                        a = gCurRacerParams->f9C;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->fA4;
                    } else {
                        a *= gCurRacerParams->fA8;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->f9C * gCurRacerParams->f98;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->f9C;
                    } else {
                        a = gCurRacerParams->f98;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->fA8 * gCurRacerParams->fA4;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->fA8;
                    } else {
                        a *= gCurRacerParams->fA4;
                    }
                }
                r->angVel.z *= a;
            } else {
                if (r->wheel[0].flags & 0x80000000) {
                    if (r->angVel.x < 0.0f) {
                        r->angVel.x *= gCurRacerParams->f98;
                    }
                    if (r->angVel.z > 0.0f) {
                        r->angVel.z *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[1].flags & 0x80000000) {
                    if (r->angVel.x < 0.0f) {
                        r->angVel.x *= gCurRacerParams->f98;
                    }
                    if (r->angVel.z < 0.0f) {
                        r->angVel.z *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[2].flags & 0x80000000) {
                    if (r->angVel.x > 0.0f) {
                        r->angVel.x *= gCurRacerParams->f98;
                    }
                    if (r->angVel.z > 0.0f) {
                        r->angVel.z *= gCurRacerParams->f98;
                    }
                }
                if (r->wheel[3].flags & 0x80000000) {
                    if (r->angVel.x > 0.0f) {
                        r->angVel.x *= gCurRacerParams->f98;
                    }
                    if (r->angVel.z < 0.0f) {
                        r->angVel.z *= gCurRacerParams->f98;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = r->angVel.x;
        f = r->angVel.z;
        g = r->vel.x * (*gCurRacerInvMtx)[1][0] + r->vel.y * (*gCurRacerInvMtx)[1][1] + r->vel.z * (*gCurRacerInvMtx)[1][2];

        gCurWheel = &r->wheel[0];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (D_80094964 - gCurWheel->compression);
        gCurWheel->compression = D_80094964;
        if (gCurWheel->suspLen < gCurRacerParams->f04) {
            gCurWheel->suspLen = gCurRacerParams->f04;
        }
        if (gCurWheel->suspLen > gCurRacerParams->f08) {
            gCurWheel->suspLen = gCurRacerParams->f08;
        }
        gCurWheel->localY = gCurRacerParams->f00 - gCurWheel->suspLen;

        gCurWheel = &r->wheel[1];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (D_80094964 - gCurWheel->compression);
        gCurWheel->compression = D_80094964;
        if (gCurWheel->suspLen < gCurRacerParams->f04) {
            gCurWheel->suspLen = gCurRacerParams->f04;
        }
        if (gCurWheel->suspLen > gCurRacerParams->f08) {
            gCurWheel->suspLen = gCurRacerParams->f08;
        }
        gCurWheel->localY = gCurRacerParams->f00 - gCurWheel->suspLen;

        gCurWheel = &r->wheel[2];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (D_80094964 - gCurWheel->compression);
        gCurWheel->compression = D_80094964;
        if (gCurWheel->suspLen < gCurRacerParams->f10) {
            gCurWheel->suspLen = gCurRacerParams->f10;
        }
        if (gCurWheel->suspLen > gCurRacerParams->f14) {
            gCurWheel->suspLen = gCurRacerParams->f14;
        }
        gCurWheel->localY = gCurRacerParams->f0C - gCurWheel->suspLen;

        gCurWheel = &r->wheel[3];
        D_80094964 = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (D_80094964 - gCurWheel->compression);
        gCurWheel->compression = D_80094964;
        if (gCurWheel->suspLen < gCurRacerParams->f10) {
            gCurWheel->suspLen = gCurRacerParams->f10;
        }
        if (gCurWheel->suspLen > gCurRacerParams->f14) {
            gCurWheel->suspLen = gCurRacerParams->f14;
        }
        gCurWheel->localY = gCurRacerParams->f0C - gCurWheel->suspLen;

        /* Orientation. */
        r->angle[0] += gPhysicsStep * r->angVel.x * 2.1474836e9f * 0.31830987f;
        r->angle[2] += gPhysicsStep * r->angVel.z * 2.1474836e9f * 0.31830987f;
        gCurRacerBody->angle[0] = MathAngleFromFloat(&r->angle[0]);
        gCurRacerBody->angle[1] = MathAngleFromFloat(&r->angle[1]);
        gCurRacerBody->angle[2] = MathAngleFromFloat(&r->angle[2]);
        r->pos.y += r->vel.y;
        MtxEulerTransAndInv(gCurRacerBody->angle, &r->pos.x, gCurRacerMtx, gCurRacerInvMtx);
        gRacerMtxPtrs[r->index] = gCurRacerMtx;
        gRacerInvMtxPtrs[r->index] = gCurRacerInvMtx;

        /* Wheel positions in world space. */
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->frontZ + r->pos.x;
        r->wheel[0].worldPos.x = (*gCurRacerMtx)[0][0] * r->wheel[0].localX + (*gCurRacerMtx)[0][1] * (r->wheel[0].localY - gCurRacerBody->frontY) + e;
        r->wheel[1].worldPos.x = (*gCurRacerMtx)[0][0] * r->wheel[1].localX + (*gCurRacerMtx)[0][1] * (r->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->frontZ + r->pos.y;
        r->wheel[0].worldPos.y = (*gCurRacerMtx)[1][0] * r->wheel[0].localX + (*gCurRacerMtx)[1][1] * (r->wheel[0].localY - gCurRacerBody->frontY) + e;
        r->wheel[1].worldPos.y = (*gCurRacerMtx)[1][0] * r->wheel[1].localX + (*gCurRacerMtx)[1][1] * (r->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->frontZ + r->pos.z;
        r->wheel[0].worldPos.z = (*gCurRacerMtx)[2][0] * r->wheel[0].localX + (*gCurRacerMtx)[2][1] * (r->wheel[0].localY - gCurRacerBody->frontY) + e;
        r->wheel[1].worldPos.z = (*gCurRacerMtx)[2][0] * r->wheel[1].localX + (*gCurRacerMtx)[2][1] * (r->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->rearZ + r->pos.x;
        r->wheel[2].worldPos.x = (*gCurRacerMtx)[0][0] * r->wheel[2].localX + (*gCurRacerMtx)[0][1] * (r->wheel[2].localY - gCurRacerBody->rearY) + e;
        r->wheel[3].worldPos.x = (*gCurRacerMtx)[0][0] * r->wheel[3].localX + (*gCurRacerMtx)[0][1] * (r->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->rearZ + r->pos.y;
        r->wheel[2].worldPos.y = (*gCurRacerMtx)[1][0] * r->wheel[2].localX + (*gCurRacerMtx)[1][1] * (r->wheel[2].localY - gCurRacerBody->rearY) + e;
        r->wheel[3].worldPos.y = (*gCurRacerMtx)[1][0] * r->wheel[3].localX + (*gCurRacerMtx)[1][1] * (r->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->rearZ + r->pos.z;
        r->wheel[2].worldPos.z = (*gCurRacerMtx)[2][0] * r->wheel[2].localX + (*gCurRacerMtx)[2][1] * (r->wheel[2].localY - gCurRacerBody->rearY) + e;
        r->wheel[3].worldPos.z = (*gCurRacerMtx)[2][0] * r->wheel[3].localX + (*gCurRacerMtx)[2][1] * (r->wheel[3].localY - gCurRacerBody->rearY) + e;

        if (i == gPhysicsSubsteps) {
            WheelFindGround(&r->wheel[0]);
        } else {
            WheelReprojectPlane(&r->wheel[0]);
        }
    }
    RacerSyncBody(r, gCurRacerBody);
}
