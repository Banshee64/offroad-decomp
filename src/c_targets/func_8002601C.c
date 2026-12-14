/* Racer physics sub-step loop (9,056 bytes): gPhysicsSubsteps sub-steps of engine,
 * wheel spin, suspension, integration, orientation and ground contact.
 * Notes (passes 29-31):
 * - The orientation matrices are a struct (MtxF34 { float m[3][4]; }): its
 *   loads are MEM_IN_STRUCT, so sched does not order them after the
 *   address-taken k/hit stack stores.
 * - The contact offset is a RacerVec3 *; per-gear ratios are an array of
 *   one-float structs (gearRatio[i - 1] gives retail's base + index addu).
 * - Variables shared as in retail: a = cube, throttle, gear factor, spin and
 *   angvel[0]; d = gap/target/fraction; w = suspension sum and ground height.
 * - Loop head: t = steer * params->steerRange is computed right after the angle copy
 *   and stored to steerAngle after the table lookups. Its loads then come early
 *   in the RTL, so sched1 places them before the second groundedWheels load (retail's
 *   v1 reuse for gCurRacerParams and that load), and the multiply's first operand
 *   is steer. Writing the steerAngle statement between the lookups instead
 *   lengthens the gBitCount2 address pseudo's life past loop.c's threshold,
 *   which hoists it into a register. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_track.h"


extern s32 RacerMoveCollideTrack(Racer *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerSyncBody(Racer *, RacerBody *);
extern void RacerRestoreCameraMode(Racer *);
extern void RacerStartRoll(Racer *, s32, s32);
extern s32 MathAngleFromFloat(float *);
extern void WheelFindGround(RacerWheel *);
extern void WheelReprojectPlane(RacerWheel *);
extern float CollGroundHeight(float, float, s32 *, s32 *, s32 *, s32 *);
extern void RacerDetachWheelObj(Racer *);
extern float AngleSinCos(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, MtxF34 *, MtxF34 *);
extern float RandSigned(void);
extern RacerVec3 *BoxLowestCorner(SceneModel *, MtxF34 *);
extern float sqrtf(float);
extern void RacerPhysicsDrive(Racer *);

extern float gIdleRpm;
extern float gReciprocals[];
extern MtxF34 *gRacerMatrices;
extern MtxF34 *gRacerInvMtx;
extern MtxF34 **gRacerMtxPtrs;
extern MtxF34 **gRacerInvMtxPtrs;
extern s32 gBitCount2[];
extern float gGearTorqueScale[];
extern float gEngineTorqueCurve[];
extern s32 gCrashImpactSounds[];
extern float gFltMaxCrash;
extern float gCrashEngineTorque;
extern float gCrashDriveTorque;
extern float gCrashWheelRpm;
extern float gCrashFrontBrake;
extern float gCrashRearBrake;
extern float gCrashAngleDelta;
extern s32 gFrontWheelsDown;
extern RacerWheel *gCurWheel;
extern float gPhysScratch;
extern s32 gWheelsDown;
extern RacerParams *gCurRacerParams;
extern s32 gRearWheelsDownPrev;
extern float gRearWheelsDownRecip;
extern MtxF34 *gCurRacerInvMtx;
extern RacerVec3 gAvgWheelNormal;
extern float gPhysSin;
extern float gPhysCos;
extern RacerWheel *gCurWheelPair;
extern float gInvContacts;
extern s32 gRacerGroundNormal;
extern MtxF34 *gCurRacerMtx;
extern TrackSection *gTrackSections;
extern s32 gPrevFrontContacts;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float gInvFrontContacts;
extern s32 gPrevContacts;
extern s32 gRearContacts;
extern RacerBody *gCurRacerBody;

/* Rebuild the body angles and orientation matrices from the racer state. */
static __inline__ void UpdateOrientation(Racer *racer)
{
    gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
    gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
    gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
    racer->heading = AngleAtan2Lerp(racer->vel.x, racer->vel.z);
    MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
    gRacerMtxPtrs[racer->index] = gCurRacerMtx;
    gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;
}

/* Racer physics: gPhysicsSubsteps sub-steps of engine, wheel spin, suspension,
   integration, orientation and ground contact. */
void RacerCrashPhysics(Racer *racer)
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
    float t;
    float w;
    RacerVec3 *p;

    count = gPhysicsSubsteps;
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    for (; count > 0; count--) {
        gCrashAngleDelta = racer->angle[0];
        t = racer->steer * gCurRacerParams->steerRange;
        gPrevFrontContacts = gBitCount2[racer->prevGroundedWheels & 3];
        gRearWheelsDownPrev = gBitCount2[(racer->prevGroundedWheels >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[racer->groundedWheels & 3];
        gRearContacts = gBitCount2[(racer->groundedWheels >> 2) & 3];
        racer->steerAngle = t;
        gWheelsDown = gFrontWheelsDown + gRearContacts;
        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            gInvContacts = gFltMaxCrash;
            gInvFrontContacts = gFltMaxCrash;
            gRearWheelsDownRecip = gFltMaxCrash;
        }
        if (racer->brake >= 0.05f) {
            a = racer->brake * racer->brake;
            a *= racer->brake;
            gCrashFrontBrake = a * 5500.0f;
            gCrashRearBrake = gCrashFrontBrake;
        } else {
            gCrashFrontBrake = 0.0f;
            gCrashRearBrake = 0.0f;
        }
        gCurWheel = &racer->wheel[2];
        if (racer->gear > 0) {
            gCrashWheelRpm = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else if (racer->gear == -1) {
            gCrashWheelRpm = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gearRatio[0] * -1.5f * racer->driveRatio;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else {
            gCrashWheelRpm = racer->throttle * 8000.0f;
        }
        a = racer->throttle * 8000.0f;
        racer->wheelRpm = racer->wheelRpm * 0.75f + gCrashWheelRpm * 0.25f;
        gCrashWheelRpm = racer->wheelRpm;
        d = a - gCrashWheelRpm;
        if (racer->gear == 1) {
            if ((gCrashWheelRpm < 2500.0f) & (d > 0.0f)) {
                if (d < 2000.0f) {
                    d = a;
                } else {
                    d = gCrashWheelRpm + 2000.0f;
                }
            } else if ((gCrashWheelRpm < 4500.0f) & (d > 0.0f)) {
                if (gCrashWheelRpm + d < 4500.0f) {
                    d = a;
                } else {
                    d = 4500.0f;
                }
            } else {
                d = gCrashWheelRpm;
            }
            if (d > 8000.0f) {
                d = 8000.0f;
            }
        } else {
            d = gCrashWheelRpm;
            if (d < 750.0f) {
                d = 750.0f;
            }
        }
        g = d * 0.002f;
        k = g;
        d = g - k;
        if (racer->gear > 0) {
            e = gEngineTorqueCurve[k] * (1.0f - d) + gEngineTorqueCurve[k + 1] * d;
            racer->flags &= ~0x400;
            gCrashEngineTorque = gCurRacerParams->engineTorque * e;
            if (racer->throttle < 0.05f) {
                gCrashEngineTorque *= 0.0f;
            }
            a = gGearTorqueScale[racer->gear] * gCurRacerParams->gearRatio[racer->gear - 1];
            gCrashDriveTorque = racer->torqueScale * gCrashEngineTorque * a;
            if (racer->flags & 0x2000) {
                gCrashWheelRpm = 750.0f;
                racer->rpm -= 1000.0f;
            }
        } else {
            gCrashDriveTorque = 0.0f;
        }
        if (gCurWheel->flags & 0x10) {
            if (gRearContacts != 0) {
                gCrashWheelRpm = 100.0f;
            } else {
                gCrashWheelRpm = 200.0f;
            }
        } else if (gCurWheel->flags & 0x20) {
            if (gRearContacts != 0) {
                gCrashWheelRpm = -100.0f;
            } else {
                gCrashWheelRpm = -200.0f;
            }
        } else {
            if (gCrashWheelRpm < 750.0f) {
                gCrashWheelRpm = racer->throttle * 8000.0f;
            }
            gCrashWheelRpm = (gCrashWheelRpm - racer->rpm) * 0.125f;
        }
        racer->rpm += gCrashWheelRpm;
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }
        racer->latAccel *= 0.4f;
        if (racer->vel.y < 0.0f && racer->airTime >= 5 && racer->vel.y < -273.77777f) {
            racer->vel.y = -273.77777f;
        }
        if (racer->flags & 0x1000) {
            racer->flags &= ~0x1000;
        }

        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (racer->grip[0] >= 0.95f) {
            racer->grip[0] = 1.0f;
        } else {
            racer->grip[0] = racer->grip[0] * 0.98f + (1.0f - 0.98f);
            if (racer->grip[0] > 1.0f) {
                racer->grip[0] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
        a = gCrashFrontBrake * gCurRacerParams->frontTorqueSplit * 0.5f;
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
        gCurWheel->spin -= a * 0.3f;
        gCurWheelPair->spin = gCurWheel->spin;

        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (racer->grip[1] >= 0.95f) {
            racer->grip[1] = 1.0f;
        } else {
            racer->grip[1] = racer->grip[1] * 0.98f + (1.0f - 0.98f);
            if (racer->grip[1] > 1.0f) {
                racer->grip[1] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        if (gCrashDriveTorque >= gCrashRearBrake) {
            if (gCrashDriveTorque > 0.0f) {
                gCurWheel->flags |= 0x10;
                gCurWheelPair->flags |= 0x10;
            }
            a = (gCrashDriveTorque - gCrashRearBrake) * gCurRacerParams->rearTorqueSplit * 0.5f;
        } else {
            gCurWheel->flags |= 0x20;
            gCurWheelPair->flags |= 0x20;
            b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            a = (gCrashRearBrake - gCrashDriveTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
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
        gCurWheel->spin += a * 0.3f;
        gCurWheelPair->spin = gCurWheel->spin;

        racer->accel.x = 0.0f;
        racer->accel.y = -0.82500005f;
        racer->accel.z = 0.0f;
        racer->vel.x += gPhysicsStep * racer->accel.x;
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->vel.z += gPhysicsStep * racer->accel.z;
        a = racer->angVel.x;
        d = racer->angVel.z;
        w = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];

        gCurWheel = &racer->wheel[0];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->frontZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[1];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->frontZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[2];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->rearZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->flags & 0x80000000) {
                if (gCurWheel->compression < 0.0f) {
                    gCurWheel->compression = 0.0f;
                }
                if (gPhysScratch < -3.911111f) {
                    gCurWheel->flags |= 2;
                }
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[3];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->rearZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        racer->angle[0] += gPhysicsStep * racer->angVel.x * 2.1474836e9f * 0.31830987f;
        racer->angle[1] += gPhysicsStep * racer->angVel.y * 2.1474836e9f * 0.31830987f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 2.1474836e9f * 0.31830987f;
        if (racer->angle[0] < -2.1474836e9f) {
            racer->angle[0] += 4294967296.0f;
        }
        if (racer->angle[0] >= 2.1474836e9f) {
            racer->angle[0] -= 4294967296.0f;
        }
        if (racer->angle[1] < -2.1474836e9f) {
            racer->angle[1] += 4294967296.0f;
        }
        if (racer->angle[1] >= 2.1474836e9f) {
            racer->angle[1] -= 4294967296.0f;
        }
        if (racer->angle[2] < -2.1474836e9f) {
            racer->angle[2] += 4294967296.0f;
        }
        if (racer->angle[2] >= 2.1474836e9f) {
            racer->angle[2] -= 4294967296.0f;
        }
        UpdateOrientation(racer);
        gCrashAngleDelta = racer->angle[0] - gCrashAngleDelta;
        if (gCrashAngleDelta < 0.0f && gCrashAngleDelta < -2.1474836e9f) {
            gCrashAngleDelta += 4294967296.0f;
        }
        if (gCrashAngleDelta > 0.0f && gCrashAngleDelta > 2.1474836e9f) {
            gCrashAngleDelta -= 4294967296.0f;
        }
        gCrashAngleDelta *= 8.381903e-8f;
        racer->spinAngle += gCrashAngleDelta < 0.0f ? -gCrashAngleDelta : gCrashAngleDelta;
        if (racer->spinAngle > 315.0f) {
            racer->angVel.x *= 0.95f;
            racer->angVel.z *= 0.95f;
        }
        if (racer->spinAngle > 337.5f) {
        crash:
            racer->flags &= ~0x20;
            racer->spinAngle = 0.0f;
            racer->physicsFunc = RacerPhysicsDrive;
            if (racer->flags & 2) {
                RacerRestoreCameraMode(racer);
            }
            break;
        }
        if (RacerMoveCollideTrack(racer) != 0) {
            UpdateOrientation(racer);
        }

        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        if (!(count & 1)) {
            if (racer->flags & 0x02000000) {
                RacerDetachWheelObj(racer);
            }
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane(&racer->wheel[0]);
        }

        if (racer->vel.y < 0.0f) {
            gCurWheel = &racer->wheel[0];
            gCurWheelPair = &racer->wheel[1];
            gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
            gCurWheel = &racer->wheel[2];
            gCurWheelPair = &racer->wheel[3];
            gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
            gAvgWheelNormal.x *= 0.25f;
            gAvgWheelNormal.y *= 0.25f;
            gAvgWheelNormal.z *= 0.25f;
            p = BoxLowestCorner(gCurRacerBody->model, gCurRacerMtx);
            w = p->y + racer->pos.y;
            hit = 0;
            k = -1;
            if (w < CollGroundHeight(p->x + racer->pos.x, p->z + racer->pos.z, &racer->section, &gRacerGroundNormal, &hit, &k)) {
                if (racer->vel.y < 0.0f) {
                    a = -racer->vel.y * 0.09625668f;
                    k = a + RandSigned() + 2.0f;
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                } else {
                    k = 0;
                }
                SoundPlayAtRacer(gCrashImpactSounds[k], racer, 0xFF);
                if (gAvgWheelNormal.x * gCurRacerMtx->m[0][1] + gAvgWheelNormal.y * gCurRacerMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerMtx->m[2][1] > 0.0f) {
                    goto crash; /* retail has one copy of the crash block (a copy here does not match) */
                }
                if (!(gTrackSections[racer->section].flags & 2)) {
                    racer->vel.y = 24.750002f;
                } else {
                    racer->vel.y = 16.5f;
                }
                racer->vel.x = 0.0f;
                racer->vel.z = 0.0f;
                RacerStartRoll(racer, 1, 1);
                racer->airTime = 0;
            }
        }

        racer->airTime++;
        gCurWheel = &racer->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        racer->prevGroundedWheels = racer->groundedWheels;
        racer->groundedWheels = 0;
        racer->forwardSpeed = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
        racer->sideSpeed = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(racer->heading, &gPhysCos);
        racer->speed = racer->vel.x * gPhysSin + racer->vel.z * gPhysCos;
        if (racer->gear != 0) {
            racer->wheelSpeed = racer->rpm * FloatRecipSafe(gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio) * 0.0017453294f * racer->wheel[2].radius;
        } else {
            racer->wheelSpeed = sqrtf(racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z);
        }
        racer->uphill *= 0.67f;
    }
    RacerSyncBody(racer, gCurRacerBody);
}
