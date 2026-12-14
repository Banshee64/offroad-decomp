/* Racer ground-physics step (9,708 bytes). Matching notes:
 * - i is both the wheel-count loop index and the sub-step counter (s5).
 * - Per-wheel flag shift through a u32 temp (k = (flags & 0x80000000) >> 1).
 * - The per-step counter resets go in counter order (B48, 47C, C2D8).
 * - gRacerForce.y accumulates the vertical force; gLocalVel is a RacerVec3;
 *   gBodyTorque.z and gRacerGroundNormal.y are read through their records.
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
extern RacerVec3 gRacerForce;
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
extern Mtx34 *gCurRacerMtx;
extern float gWheelLoad1;
extern RacerVec3 gBodyTorque;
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
void RacerPhysicsPreRace(Racer *racer)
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
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    for (i = 0; i < 4; i++) {
        gCurWheel = &racer->wheel[i];
        if (gCurWheel->flags & 0x80000000) {
            gWheelsDown++;
            if (i < 2) {
                gFrontWheelsDown++;
            } else {
                gRearContacts++;
            }
        }
    }
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    RacerCheckFullInput(racer);
    for (i = gPhysicsSubsteps; i > 0; i--) {
        racer->steerAngle = racer->steer * gCurRacerParams->steerRange * 4.0f;
        racer->flags |= 0x10000;
        gCurWheel = &racer->wheel[0];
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
            racer->flags &= ~0x10000;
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
                if (racer->angVel.x < 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z > 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[1];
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
            racer->flags &= ~0x10000;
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
                if (racer->angVel.x < 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z < 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[2];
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
            racer->flags &= ~0x10000;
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
                if (racer->angVel.x > 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z > 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gRearContacts++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[3];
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
            racer->flags &= ~0x10000;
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
                if (racer->angVel.x > 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z < 0.0f) {
                    racer->angVel.z = 0.0f;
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
            racer->flags |= 0x20000;
            racer->airTime++;
            gInvContacts = gFltMaxPreRace;
            gInvFrontContacts = gFltMaxPreRace;
            gRearWheelsDownRecip = gFltMaxPreRace;
        }

        /* Engine speed. */
        gPreRaceRpmDelta = racer->throttle * 8000.0f;
        if (racer->flags & 0x400) {
            racer->wheelRpm = racer->wheelRpm * 0.5f + gPreRaceRpmDelta * 0.5f;
        } else {
            racer->wheelRpm = racer->wheelRpm * 0.75f + gPreRaceRpmDelta * 0.25f;
        }
        gPreRaceRpmDelta = racer->wheelRpm;
        gPreRaceRpmDelta -= racer->rpm;
        if (gPreRaceRpmDelta > 0.0f) {
            racer->rpm += gPreRaceRpmDelta * 0.125f;
        } else {
            racer->rpm += gPreRaceRpmDelta * 0.0625f;
        }
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }

        /* Axle forces. */
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[0], &gPhysCos);
        gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
        a = racer->rpm * 0.2f * 0.000125f;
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
        racer->wheelLoad[0] = gWheelLoad0;
        racer->wheelLoad[1] = gWheelLoad1;
        racer->wheelLoad[2] = gWheelLoad2;
        racer->wheelLoad[3] = gWheel3Load;
        if (gWheelLoad2 > 0.0f) {
            gWheelLoad2 = 0.0f;
        }
        if (gWheel3Load > 0.0f) {
            gWheel3Load = 0.0f;
        }
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        gRacerForce.y = 0.0f;
        gBodyTorque.x = 0.0f;
        gBodyTorque.z = 0.0f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        gRearAxleBaseLoad = -gRearAxleForce * 1.1f;

        /* Front axle. */
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (racer->wheel[0].flags & 0x80000000) {
                gRacerGroundNormal.x += racer->wheel[0].normal.x;
                gRacerGroundNormal.y += racer->wheel[0].normal.y;
                gRacerGroundNormal.z += racer->wheel[0].normal.z;
                f = -racer->wheel[0].suspLen * gCurRacerParams->frontSpring;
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
                gRacerForce.y += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= g * 0.5f * gCurRacerParams->frontHalfTrack;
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
                gRacerForce.y += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->frontHalfTrack;
            }
            gRacerGroundNormal.x *= gInvFrontContacts;
            gRacerGroundNormal.y *= gInvFrontContacts;
            gRacerGroundNormal.z *= gInvFrontContacts;
            if (gPhysScratch < 0.0f) {
                gRacerForce.y -= 2.0f * gCurRacerParams->frontMass * 1.1f;
            } else {
                gRacerForce.y += gPhysScratch * (*gCurRacerMtx)[1][1];
            }
            g = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            gPhysScratch = g;
            gRacerForce.y += gTotalWheelLoad * gRacerGroundNormal.y;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->frontMass * 1.1f;
            b = gFrontAxleBaseLoad - gPhysScratch;
            gRacerForce.y += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
            }
        }

        /* Rear axle. */
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gRearContacts != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (racer->wheel[2].flags & 0x80000000) {
                gRacerGroundNormal.x += racer->wheel[2].normal.x;
                gRacerGroundNormal.y += racer->wheel[2].normal.y;
                gRacerGroundNormal.z += racer->wheel[2].normal.z;
                f = -racer->wheel[2].suspLen * gCurRacerParams->rearSpring;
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
                gRacerForce.y += a;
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
                gRacerForce.y += a;
                g = a * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += g * gCurRacerParams->rearHalfTrack;
            }
            gRacerGroundNormal.x *= gRearWheelsDownRecip;
            gRacerGroundNormal.y *= gRearWheelsDownRecip;
            gRacerGroundNormal.z *= gRearWheelsDownRecip;
            if (gPhysScratch < 0.0f) {
                gRacerForce.y -= 2.0f * gCurRacerParams->rearMass * 1.1f;
            } else {
                gRacerForce.y += gPhysScratch * (*gCurRacerMtx)[1][1];
            }
            g = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            gPhysScratch = g;
            gRacerForce.y += gTotalWheelLoad * gRacerGroundNormal.y;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->rearMass * 1.1f;
            b = gRearAxleBaseLoad - gPhysScratch;
            gRacerForce.y += b;
            if (gWheelsDown != 0) {
                g = b * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x -= g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * (*gCurRacerInvMtx)[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        racer->accel.y = gRacerForce.y * FloatRecipSafe(gTotalAxleForce);
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        racer->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        racer->angVel.x += gPhysicsStep * racer->angAccel.x;
        racer->angVel.z += gPhysicsStep * racer->angAccel.z;

        /* Ground friction. */
        if (gWheelsDown != 0) {
            if ((racer->wheel[0].flags & 0x80000000 || racer->wheel[1].flags & 0x80000000)
                && (racer->wheel[2].flags & 0x80000000 || racer->wheel[3].flags & 0x80000000)) {
                gLocalVel.x = racer->vel.x * (*gCurRacerInvMtx)[0][0] + racer->vel.y * (*gCurRacerInvMtx)[0][1] + racer->vel.z * (*gCurRacerInvMtx)[0][2];
                gLocalVel.y = racer->vel.x * (*gCurRacerInvMtx)[1][0] + racer->vel.y * (*gCurRacerInvMtx)[1][1] + racer->vel.z * (*gCurRacerInvMtx)[1][2];
                gLocalVel.z = racer->vel.x * (*gCurRacerInvMtx)[2][0] + racer->vel.y * (*gCurRacerInvMtx)[2][1] + racer->vel.z * (*gCurRacerInvMtx)[2][2];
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
                racer->vel.y = gLocalVel.x * (*gCurRacerMtx)[1][0] + gLocalVel.y * (*gCurRacerMtx)[1][1] + gLocalVel.z * (*gCurRacerMtx)[1][2];
                if (racer->angVel.x > 0.0f) {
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
                racer->angVel.x *= a;
                if (racer->angVel.z > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                }
                racer->angVel.z *= a;
            } else {
                if (racer->wheel[0].flags & 0x80000000) {
                    if (racer->angVel.x < 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z > 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[1].flags & 0x80000000) {
                    if (racer->angVel.x < 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z < 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[2].flags & 0x80000000) {
                    if (racer->angVel.x > 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z > 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[3].flags & 0x80000000) {
                    if (racer->angVel.x > 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z < 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = racer->angVel.x;
        f = racer->angVel.z;
        g = racer->vel.x * (*gCurRacerInvMtx)[1][0] + racer->vel.y * (*gCurRacerInvMtx)[1][1] + racer->vel.z * (*gCurRacerInvMtx)[1][2];

        gCurWheel = &racer->wheel[0];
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

        gCurWheel = &racer->wheel[1];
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

        gCurWheel = &racer->wheel[2];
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

        gCurWheel = &racer->wheel[3];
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
        racer->angle[0] += gPhysicsStep * racer->angVel.x * 2.1474836e9f * 0.31830987f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 2.1474836e9f * 0.31830987f;
        gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
        gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
        racer->pos.y += racer->vel.y;
        MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
        gRacerMtxPtrs[racer->index] = gCurRacerMtx;
        gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;

        /* Wheel positions in world space. */
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        racer->wheel[0].worldPos.x = (*gCurRacerMtx)[0][0] * racer->wheel[0].localX + (*gCurRacerMtx)[0][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.x = (*gCurRacerMtx)[0][0] * racer->wheel[1].localX + (*gCurRacerMtx)[0][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        racer->wheel[0].worldPos.y = (*gCurRacerMtx)[1][0] * racer->wheel[0].localX + (*gCurRacerMtx)[1][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.y = (*gCurRacerMtx)[1][0] * racer->wheel[1].localX + (*gCurRacerMtx)[1][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        racer->wheel[0].worldPos.z = (*gCurRacerMtx)[2][0] * racer->wheel[0].localX + (*gCurRacerMtx)[2][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.z = (*gCurRacerMtx)[2][0] * racer->wheel[1].localX + (*gCurRacerMtx)[2][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = (*gCurRacerMtx)[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        racer->wheel[2].worldPos.x = (*gCurRacerMtx)[0][0] * racer->wheel[2].localX + (*gCurRacerMtx)[0][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.x = (*gCurRacerMtx)[0][0] * racer->wheel[3].localX + (*gCurRacerMtx)[0][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        racer->wheel[2].worldPos.y = (*gCurRacerMtx)[1][0] * racer->wheel[2].localX + (*gCurRacerMtx)[1][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.y = (*gCurRacerMtx)[1][0] * racer->wheel[3].localX + (*gCurRacerMtx)[1][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = (*gCurRacerMtx)[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        racer->wheel[2].worldPos.z = (*gCurRacerMtx)[2][0] * racer->wheel[2].localX + (*gCurRacerMtx)[2][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.z = (*gCurRacerMtx)[2][0] * racer->wheel[3].localX + (*gCurRacerMtx)[2][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;

        if (i == gPhysicsSubsteps) {
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane(&racer->wheel[0]);
        }
    }
    RacerSyncBody(racer, gCurRacerBody);
}
