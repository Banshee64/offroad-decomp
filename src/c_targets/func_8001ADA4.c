/* Racer ground-physics step (9,708 bytes). Matching notes:
 * - i is both the wheel-count loop index and the sub-step counter (s5).
 * - Per-wheel flag shift through a u32 temp (k = (flags & 0x80000000) >> 1).
 * - The per-step counter resets go in counter order (B48, 47C, C2D8).
 * - D_80090400 is an array; gLocalVel is a RacerVec3; D_80105D90 and
 *   D_801033E8 are read through their own symbols in one spot each.
 * - Second axle block: `c = p->cgHeight; c *= p->frontGrip; f = c * cos;` -- the
 *   reassignment of c drops the cgHeight load from CSE, so the later
 *   `f = p->cgHeight * p->rearGrip * cos` reloads it as retail does; f is reused for
 *   both axle products.
 * - All four suspension heights use frontZ (retail reads 0x6C for the
 *   rear wheels as well). */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_scene.h"

typedef float Mtx34[3][4];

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
extern float gRearAxleBaseLoad;
extern float D_80090400[];
extern s32 gFrontWheelsDown;
extern RacerWheel *gCurWheel;
extern float gPhysScratch;
extern s32 gWheelsDown;
extern RacerParams *gCurRacerParams;
extern float gWheel1GripLoad;
extern float gWheel2GripLoad;
extern float gFrontAxleBaseLoad;
extern s32 gRearWheelsDownPrev;
extern RacerVec3 gLocalVel;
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
extern RacerVec3 gRacerGroundNormal;
extern float D_801033E8;
extern Mtx34 *gCurRacerMtx;
extern float gWheelLoad1;
extern RacerVec3 gBodyTorque;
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
        r->steerAngle = r->steer * gCurRacerParams->steerRange * 4.0f;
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
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring - gCurRacerParams->frontMass * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->frontBump;
        } else {
            a *= gCurRacerParams->frontRebound;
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
            if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
                gCurWheel->flags |= 2;
                if (r->angVel.x < 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z > 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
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
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring - gCurRacerParams->frontMass * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->frontBump;
        } else {
            a *= gCurRacerParams->frontRebound;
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
            if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
                gCurWheel->flags |= 2;
                if (r->angVel.x < 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z < 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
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
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring - gCurRacerParams->rearMass * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->rearBump;
        } else {
            a *= gCurRacerParams->rearRebound;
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
            if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
                gCurWheel->flags |= 2;
                if (r->angVel.x > 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z > 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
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
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring - gCurRacerParams->rearMass * 1.1f * (*gCurRacerInvMtx)[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->rearBump;
        } else {
            a *= gCurRacerParams->rearRebound;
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
            if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
                gCurWheel->flags |= 2;
                if (r->angVel.x > 0.0f) {
                    r->angVel.x = 0.0f;
                }
                if (r->angVel.z < 0.0f) {
                    r->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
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
        gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
        a = r->rpm * 0.2f * 0.000125f;
        gFrontAxleBaseLoad = gTotalWheelLoad * ((-gCurRacerParams->rearAxleZ * gPhysCos - gCurRacerParams->cgHeight * gPhysSin) * gCurRacerParams->invWheelbase - a);
        gRearAxleBaseLoad = gTotalWheelLoad * ((gCurRacerParams->frontAxleZ * gPhysCos + gCurRacerParams->cgHeight * gPhysSin) * gCurRacerParams->invWheelbase + a);
        if (gFrontAxleBaseLoad > 0.0f) {
            gFrontAxleBaseLoad = 0.0f;
        }
        if (gRearAxleBaseLoad > 0.0f) {
            gRearAxleBaseLoad = 0.0f;
        }
        gFrontAxleForce = -gFrontAxleBaseLoad * 0.91f;
        gRearAxleForce = -gRearAxleBaseLoad * 0.91f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[2], &gPhysCos);
        c = gCurRacerParams->cgHeight;
        c *= gCurRacerParams->frontGrip;
        f = c * gPhysSin;
        d = gPhysCos * 0.5f;
        gWheelLoad0 = gFrontAxleBaseLoad * (d + f);
        gWheelLoad1 = gFrontAxleBaseLoad * (d - f);
        f = gCurRacerParams->cgHeight * gCurRacerParams->rearGrip * gPhysSin;
        gWheelLoad2 = gRearAxleBaseLoad * (d + f);
        gWheel3Load = gRearAxleBaseLoad * (d - f);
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
        gRearAxleBaseLoad = -gRearAxleForce * 1.1f;

        /* Front axle. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (r->wheel[0].flags & 0x80000000) {
                gRacerGroundNormal.x += r->wheel[0].normal.x;
                gRacerGroundNormal.y += r->wheel[0].normal.y;
                gRacerGroundNormal.z += r->wheel[0].normal.z;
                f = -r->wheel[0].suspLen * gCurRacerParams->frontSpring;
                gTotalWheelLoad += gWheelLoad0;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->frontMass * 1.1f;
                    g = (gWheelLoad0 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad0 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= g * gCurRacerParams->frontHalfTrack;
            } else {
                a = gWheelLoad0 - gCurRacerParams->frontMass * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                D_80105D90 -= g * 0.5f * gCurRacerParams->frontHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->frontSpring;
                gTotalWheelLoad += gWheelLoad1;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->frontMass * 1.1f;
                    g = (gWheelLoad1 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad1 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += g * gCurRacerParams->frontHalfTrack;
            } else {
                a = gWheelLoad1 - gCurRacerParams->frontMass * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->frontHalfTrack;
            }
            gRacerGroundNormal.x *= gInvFrontContacts;
            gRacerGroundNormal.y *= gInvFrontContacts;
            gRacerGroundNormal.z *= gInvFrontContacts;
            if (gPhysScratch < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->frontMass * 1.1f;
            } else {
                D_80090400[0] += gPhysScratch * (*gCurRacerMtx)[1][1];
            }
            g = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            gPhysScratch = g;
            D_80090400[0] += gTotalWheelLoad * D_801033E8;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->frontMass * 1.1f;
            b = gFrontAxleBaseLoad - gPhysScratch;
            D_80090400[0] += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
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
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (r->wheel[2].flags & 0x80000000) {
                gRacerGroundNormal.x += r->wheel[2].normal.x;
                gRacerGroundNormal.y += r->wheel[2].normal.y;
                gRacerGroundNormal.z += r->wheel[2].normal.z;
                f = -r->wheel[2].suspLen * gCurRacerParams->rearSpring;
                gTotalWheelLoad += gWheelLoad2;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->rearMass * 1.1f;
                    g = (gWheelLoad2 - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheelLoad2 * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= g * 0.5f * gCurRacerParams->rearHalfTrack;
            } else {
                a = gWheelLoad2 - gCurRacerParams->rearMass * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= g * gCurRacerParams->rearHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->rearSpring;
                gTotalWheelLoad += gWheel3Load;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->rearMass * 1.1f;
                    g = (gWheel3Load - f) * (*gCurRacerInvMtx)[1][1];
                } else {
                    g = gWheel3Load * (*gCurRacerInvMtx)[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->rearHalfTrack;
            } else {
                a = gWheel3Load - gCurRacerParams->rearMass * 1.1f;
                D_80090400[0] += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += g * gCurRacerParams->rearHalfTrack;
            }
            gRacerGroundNormal.x *= gRearWheelsDownRecip;
            gRacerGroundNormal.y *= gRearWheelsDownRecip;
            gRacerGroundNormal.z *= gRearWheelsDownRecip;
            if (gPhysScratch < 0.0f) {
                D_80090400[0] -= 2.0f * gCurRacerParams->rearMass * 1.1f;
            } else {
                D_80090400[0] += gPhysScratch * (*gCurRacerMtx)[1][1];
            }
            g = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            gPhysScratch = g;
            D_80090400[0] += gTotalWheelLoad * D_801033E8;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->rearMass * 1.1f;
            b = gRearAxleBaseLoad - gPhysScratch;
            D_80090400[0] += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x -= g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        r->accel.y = D_80090400[0] * FloatRecipSafe(gTotalAxleForce);
        r->vel.y += gPhysicsStep * r->accel.y;
        r->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        r->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        r->angVel.x += gPhysicsStep * r->angAccel.x;
        r->angVel.z += gPhysicsStep * r->angAccel.z;

        /* Ground friction. */
        if (gWheelsDown != 0) {
            if ((r->wheel[0].flags & 0x80000000 || r->wheel[1].flags & 0x80000000)
                && (r->wheel[2].flags & 0x80000000 || r->wheel[3].flags & 0x80000000)) {
                gLocalVel.x = r->vel.x * (*gCurRacerInvMtx)[0][0] + r->vel.y * (*gCurRacerInvMtx)[0][1] + r->vel.z * (*gCurRacerInvMtx)[0][2];
                gLocalVel.y = r->vel.x * (*gCurRacerInvMtx)[1][0] + r->vel.y * (*gCurRacerInvMtx)[1][1] + r->vel.z * (*gCurRacerInvMtx)[1][2];
                gLocalVel.z = r->vel.x * (*gCurRacerInvMtx)[2][0] + r->vel.y * (*gCurRacerInvMtx)[2][1] + r->vel.z * (*gCurRacerInvMtx)[2][2];
                if (gLocalVel.y < 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                }
                gLocalVel.y *= a;
                r->vel.y = gLocalVel.x * (*gCurRacerMtx)[1][0] + gLocalVel.y * (*gCurRacerMtx)[1][1] + gLocalVel.z * (*gCurRacerMtx)[1][2];
                if (r->angVel.x > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                }
                r->angVel.x *= a;
                if (r->angVel.z > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (r->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                }
                r->angVel.z *= a;
            } else {
                if (r->wheel[0].flags & 0x80000000) {
                    if (r->angVel.x < 0.0f) {
                        r->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (r->angVel.z > 0.0f) {
                        r->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (r->wheel[1].flags & 0x80000000) {
                    if (r->angVel.x < 0.0f) {
                        r->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (r->angVel.z < 0.0f) {
                        r->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (r->wheel[2].flags & 0x80000000) {
                    if (r->angVel.x > 0.0f) {
                        r->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (r->angVel.z > 0.0f) {
                        r->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (r->wheel[3].flags & 0x80000000) {
                    if (r->angVel.x > 0.0f) {
                        r->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (r->angVel.z < 0.0f) {
                        r->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = r->angVel.x;
        f = r->angVel.z;
        g = r->vel.x * (*gCurRacerInvMtx)[1][0] + r->vel.y * (*gCurRacerInvMtx)[1][1] + r->vel.z * (*gCurRacerInvMtx)[1][2];

        gCurWheel = &r->wheel[0];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &r->wheel[1];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &r->wheel[2];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        gCurWheel = &r->wheel[3];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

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
