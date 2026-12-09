/* Racer physics sub-step loop (9,056 bytes): gPhysicsSubsteps sub-steps of engine,
 * wheel spin, suspension, integration, orientation and ground contact.
 * Notes (passes 29-31):
 * - The orientation matrices are a struct (Mtx34 { float m[3][4]; }): its
 *   loads are MEM_IN_STRUCT, so sched does not order them after the
 *   address-taken k/hit stack stores.
 * - The contact offset is a Vec3f *; per-gear ratios are an array of
 *   one-float structs (gear[i].ratio gives retail's base + index addu).
 * - Variables shared as in retail: a = cube, throttle, gear factor, spin and
 *   angvel[0]; d = gap/target/fraction; w = suspension sum and ground height.
 * - Loop head: t = unk20 * params->f54 is computed right after the angle copy
 *   and stored to unk114 after the table lookups. Its loads then come early
 *   in the RTL, so sched1 places them before the second unkC8 load (retail's
 *   v1 reuse for gCurRacerParams and that load), and the multiply's first operand
 *   is unk20. Writing the unk114 statement between the lookups instead
 *   lengthens the gBitCount2 address pseudo's life past loop.c's threshold,
 *   which hoists it into a register. */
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

extern s32 RacerMoveCollideGround(Racer *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerSyncBody(Racer *, Body *);
extern void RacerStartCrashTask(Racer *);
extern void RacerStartRoll(Racer *, s32, s32);
extern s32 MathAngleFromFloat(float *);
extern void WheelFindGround(Wheel *);
extern void WheelReprojectPlane(Wheel *);
extern float CollGroundHeight(float, float, s32 *, s32 *, s32 *, s32 *);
extern void RacerDetachWheelObj(Racer *);
extern float AngleSinCos(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, Mtx34 *, Mtx34 *);
extern float RandSigned(void);
extern Vec3f *BoxLowestCorner(s32, Mtx34 *);
extern float sqrtf(float);
extern void RacerPhysicsDrive(void);

extern float gIdleRpm;
extern float gReciprocals[];
extern Mtx34 *gRacerMatrices;
extern Mtx34 *gRacerInvMtx;
extern Mtx34 **gRacerMtxPtrs;
extern Mtx34 **gRacerInvMtxPtrs;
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
extern Wheel *gCurWheel;
extern float D_80094964;
extern s32 gWheelsDown;
extern Params *gCurRacerParams;
extern s32 gRearWheelsDownPrev;
extern float gRearWheelsDownRecip;
extern Mtx34 *gCurRacerInvMtx;
extern Vec3f gAvgWheelNormal;
extern float gPhysSin;
extern float gPhysCos;
extern Wheel *gCurWheelPair;
extern float gInvContacts;
extern s32 gRacerGroundNormal;
extern Mtx34 *gCurRacerMtx;
extern SurfaceInfo *gTrackSections;
extern s32 gPrevFrontContacts;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float gInvFrontContacts;
extern s32 gPrevContacts;
extern s32 gRearContacts;
extern Body *gCurRacerBody;

/* Rebuild the body angles and orientation matrices from the racer state. */
static __inline__ void UpdateOrientation(Racer *r)
{
    gCurRacerBody->angle[0] = MathAngleFromFloat(&r->angle[0]);
    gCurRacerBody->angle[1] = MathAngleFromFloat(&r->angle[1]);
    gCurRacerBody->angle[2] = MathAngleFromFloat(&r->angle[2]);
    r->unkF8 = AngleAtan2Lerp(r->vel[0], r->vel[2]);
    MtxEulerTransAndInv(gCurRacerBody->angle, r->pos, gCurRacerMtx, gCurRacerInvMtx);
    gRacerMtxPtrs[r->id] = gCurRacerMtx;
    gRacerInvMtxPtrs[r->id] = gCurRacerInvMtx;
}

/* Racer physics: gPhysicsSubsteps sub-steps of engine, wheel spin, suspension,
   integration, orientation and ground contact. */
void RacerCrashPhysics(Racer *r)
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
    Vec3f *p;

    count = gPhysicsSubsteps;
    gCurRacerParams = r->params;
    gCurRacerBody = r->body;
    gCurRacerMtx = &gRacerMatrices[r->id];
    gCurRacerInvMtx = &gRacerInvMtx[r->id];
    for (; count > 0; count--) {
        gCrashAngleDelta = r->angle[0];
        t = r->unk20 * gCurRacerParams->f54;
        gPrevFrontContacts = gBitCount2[r->unkCC & 3];
        gRearWheelsDownPrev = gBitCount2[(r->unkCC >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[r->unkC8 & 3];
        gRearContacts = gBitCount2[(r->unkC8 >> 2) & 3];
        r->unk114 = t;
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
        if (r->unk28 >= 0.05f) {
            a = r->unk28 * r->unk28;
            a *= r->unk28;
            gCrashFrontBrake = a * 5500.0f;
            gCrashRearBrake = gCrashFrontBrake;
        } else {
            gCrashFrontBrake = 0.0f;
            gCrashRearBrake = 0.0f;
        }
        gCurWheel = &r->wheel[2];
        if (r->gear > 0) {
            gCrashWheelRpm = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gear[r->gear].ratio * r->unk2D4;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else if (r->gear == -1) {
            gCrashWheelRpm = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gear[1].ratio * -1.5f * r->unk2D4;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else {
            gCrashWheelRpm = r->throttle * 8000.0f;
        }
        a = r->throttle * 8000.0f;
        r->unkD4 = r->unkD4 * 0.75f + gCrashWheelRpm * 0.25f;
        gCrashWheelRpm = r->unkD4;
        d = a - gCrashWheelRpm;
        if (r->gear == 1) {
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
        if (r->gear > 0) {
            e = gEngineTorqueCurve[k] * (1.0f - d) + gEngineTorqueCurve[k + 1] * d;
            r->flags &= ~0x400;
            gCrashEngineTorque = gCurRacerParams->f90 * e;
            if (r->throttle < 0.05f) {
                gCrashEngineTorque *= 0.0f;
            }
            a = gGearTorqueScale[r->gear] * gCurRacerParams->gear[r->gear].ratio;
            gCrashDriveTorque = r->unk2D8 * gCrashEngineTorque * a;
            if (r->flags & 0x2000) {
                gCrashWheelRpm = 750.0f;
                r->rpm -= 1000.0f;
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
                gCrashWheelRpm = r->throttle * 8000.0f;
            }
            gCrashWheelRpm = (gCrashWheelRpm - r->rpm) * 0.125f;
        }
        r->rpm += gCrashWheelRpm;
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < gIdleRpm) {
            r->rpm = gIdleRpm;
        }
        r->unkDC *= 0.4f;
        if (r->vel[1] < 0.0f && r->unk104 >= 5 && r->vel[1] < -273.77777f) {
            r->vel[1] = -273.77777f;
        }
        if (r->flags & 0x1000) {
            r->flags &= ~0x1000;
        }

        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (r->grip[0] >= 0.95f) {
            r->grip[0] = 1.0f;
        } else {
            r->grip[0] = r->grip[0] * 0.98f + (1.0f - 0.98f);
            if (r->grip[0] > 1.0f) {
                r->grip[0] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
        a = gCrashFrontBrake * gCurRacerParams->f20 * 0.5f;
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

        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (r->grip[1] >= 0.95f) {
            r->grip[1] = 1.0f;
        } else {
            r->grip[1] = r->grip[1] * 0.98f + (1.0f - 0.98f);
            if (r->grip[1] > 1.0f) {
                r->grip[1] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        if (gCrashDriveTorque >= gCrashRearBrake) {
            if (gCrashDriveTorque > 0.0f) {
                gCurWheel->flags |= 0x10;
                gCurWheelPair->flags |= 0x10;
            }
            a = (gCrashDriveTorque - gCrashRearBrake) * gCurRacerParams->f2C * 0.5f;
        } else {
            gCurWheel->flags |= 0x20;
            gCurWheelPair->flags |= 0x20;
            b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            a = (gCrashRearBrake - gCrashDriveTorque) * gCurRacerParams->f2C * 0.5f;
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

        r->accel[0] = 0.0f;
        r->accel[1] = -0.82500005f;
        r->accel[2] = 0.0f;
        r->vel[0] += gPhysicsStep * r->accel[0];
        r->vel[1] += gPhysicsStep * r->accel[1];
        r->vel[2] += gPhysicsStep * r->accel[2];
        a = r->angvel[0];
        d = r->angvel[2];
        w = r->vel[0] * gCurRacerInvMtx->m[1][0] + r->vel[1] * gCurRacerInvMtx->m[1][1] + r->vel[2] * gCurRacerInvMtx->m[1][2];

        gCurWheel = &r->wheel[0];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            D_80094964 = gCurWheel->len * gCurRacerParams->f94;
            D_80094964 = D_80094964 * FloatRecipSafe(gCurRacerParams->f18) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= gCurRacerParams->f98;
            } else {
                D_80094964 *= gCurRacerParams->f9C;
            }
            gCurWheel->f18 += D_80094964;
        }
        D_80094964 = a * gCurRacerBody->frontZ - d * gCurWheel->x + w;
        h = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * h;
        if (gCurWheel->len < gCurRacerParams->f04) {
            gCurWheel->len = gCurRacerParams->f04;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && D_80094964 < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->len > gCurRacerParams->f08) {
            gCurWheel->len = gCurRacerParams->f08;
            if (gCurWheel->f18 > 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
        }
        gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;

        gCurWheel = &r->wheel[1];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            D_80094964 = gCurWheel->len * gCurRacerParams->f94;
            D_80094964 = D_80094964 * FloatRecipSafe(gCurRacerParams->f18) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= gCurRacerParams->f98;
            } else {
                D_80094964 *= gCurRacerParams->f9C;
            }
            gCurWheel->f18 += D_80094964;
        }
        D_80094964 = a * gCurRacerBody->frontZ - d * gCurWheel->x + w;
        h = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * h;
        if (gCurWheel->len < gCurRacerParams->f04) {
            gCurWheel->len = gCurRacerParams->f04;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && D_80094964 < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->len > gCurRacerParams->f08) {
            gCurWheel->len = gCurRacerParams->f08;
            if (gCurWheel->f18 > 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
        }
        gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;

        gCurWheel = &r->wheel[2];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            D_80094964 = gCurWheel->len * gCurRacerParams->fA0;
            D_80094964 = D_80094964 * FloatRecipSafe(gCurRacerParams->f24) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= gCurRacerParams->fA4;
            } else {
                D_80094964 *= gCurRacerParams->fA8;
            }
            gCurWheel->f18 += D_80094964;
        }
        D_80094964 = a * gCurRacerBody->rearZ - d * gCurWheel->x + w;
        h = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * h;
        if (gCurWheel->len < gCurRacerParams->f10) {
            gCurWheel->len = gCurRacerParams->f10;
            if (gCurWheel->flags & 0x80000000) {
                if (gCurWheel->f18 < 0.0f) {
                    gCurWheel->f18 = 0.0f;
                }
                if (D_80094964 < -3.911111f) {
                    gCurWheel->flags |= 2;
                }
            }
        }
        if (gCurWheel->len > gCurRacerParams->f14) {
            gCurWheel->len = gCurRacerParams->f14;
            if (gCurWheel->f18 > 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
        }
        gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;

        gCurWheel = &r->wheel[3];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            D_80094964 = gCurWheel->len * gCurRacerParams->fA0;
            D_80094964 = D_80094964 * FloatRecipSafe(gCurRacerParams->f24) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (D_80094964 > 0.0f) {
                D_80094964 *= gCurRacerParams->fA4;
            } else {
                D_80094964 *= gCurRacerParams->fA8;
            }
            gCurWheel->f18 += D_80094964;
        }
        D_80094964 = a * gCurRacerBody->rearZ - d * gCurWheel->x + w;
        h = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * h;
        if (gCurWheel->len < gCurRacerParams->f10) {
            gCurWheel->len = gCurRacerParams->f10;
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && D_80094964 < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->len > gCurRacerParams->f14) {
            gCurWheel->len = gCurRacerParams->f14;
            if (gCurWheel->f18 > 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
        }
        gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;

        r->angle[0] += gPhysicsStep * r->angvel[0] * 2.1474836e9f * 0.31830987f;
        r->angle[1] += gPhysicsStep * r->angvel[1] * 2.1474836e9f * 0.31830987f;
        r->angle[2] += gPhysicsStep * r->angvel[2] * 2.1474836e9f * 0.31830987f;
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
        gCrashAngleDelta = r->angle[0] - gCrashAngleDelta;
        if (gCrashAngleDelta < 0.0f && gCrashAngleDelta < -2.1474836e9f) {
            gCrashAngleDelta += 4294967296.0f;
        }
        if (gCrashAngleDelta > 0.0f && gCrashAngleDelta > 2.1474836e9f) {
            gCrashAngleDelta -= 4294967296.0f;
        }
        gCrashAngleDelta *= 8.381903e-8f;
        r->unk110 += gCrashAngleDelta < 0.0f ? -gCrashAngleDelta : gCrashAngleDelta;
        if (r->unk110 > 315.0f) {
            r->angvel[0] *= 0.95f;
            r->angvel[2] *= 0.95f;
        }
        if (r->unk110 > 337.5f) {
        crash:
            r->flags &= ~0x20;
            r->unk110 = 0.0f;
            r->callback = RacerPhysicsDrive;
            if (r->flags & 2) {
                RacerStartCrashTask(r);
            }
            break;
        }
        if (RacerMoveCollideGround(r) != 0) {
            UpdateOrientation(r);
        }

        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + r->pos[0];
        gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->frontY) + b;
        gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + r->pos[1];
        gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->frontY) + b;
        gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + r->pos[2];
        gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->frontY) + b;
        gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + b;
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + r->pos[0];
        gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->rearY) + b;
        gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + r->pos[1];
        gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->rearY) + b;
        gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + r->pos[2];
        gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->rearY) + b;
        gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + b;
        if (!(count & 1)) {
            if (r->flags & 0x02000000) {
                RacerDetachWheelObj(r);
            }
            WheelFindGround(&r->wheel[0]);
        } else {
            WheelReprojectPlane(&r->wheel[0]);
        }

        if (r->vel[1] < 0.0f) {
            gCurWheel = &r->wheel[0];
            gCurWheelPair = &r->wheel[1];
            gAvgWheelNormal.x = gCurWheel->f28[0] + gCurWheelPair->f28[0];
            gAvgWheelNormal.y = gCurWheel->f28[1] + gCurWheelPair->f28[1];
            gAvgWheelNormal.z = gCurWheel->f28[2] + gCurWheelPair->f28[2];
            gCurWheel = &r->wheel[2];
            gCurWheelPair = &r->wheel[3];
            gAvgWheelNormal.x += gCurWheel->f28[0] + gCurWheelPair->f28[0];
            gAvgWheelNormal.y += gCurWheel->f28[1] + gCurWheelPair->f28[1];
            gAvgWheelNormal.z += gCurWheel->f28[2] + gCurWheelPair->f28[2];
            gAvgWheelNormal.x *= 0.25f;
            gAvgWheelNormal.y *= 0.25f;
            gAvgWheelNormal.z *= 0.25f;
            p = BoxLowestCorner(gCurRacerBody->unk54, gCurRacerMtx);
            w = p->y + r->pos[1];
            hit = 0;
            k = -1;
            if (w < CollGroundHeight(p->x + r->pos[0], p->z + r->pos[2], &r->surface, &gRacerGroundNormal, &hit, &k)) {
                if (r->vel[1] < 0.0f) {
                    a = -r->vel[1] * 0.09625668f;
                    k = a + RandSigned() + 2.0f;
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                } else {
                    k = 0;
                }
                SoundPlayAtRacer(gCrashImpactSounds[k], r, 0xFF);
                if (gAvgWheelNormal.x * gCurRacerMtx->m[0][1] + gAvgWheelNormal.y * gCurRacerMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerMtx->m[2][1] > 0.0f) {
                    goto crash;
                }
                if (!(gTrackSections[r->surface].flags & 2)) {
                    r->vel[1] = 24.750002f;
                } else {
                    r->vel[1] = 16.5f;
                }
                r->vel[0] = 0.0f;
                r->vel[2] = 0.0f;
                RacerStartRoll(r, 1, 1);
                r->unk104 = 0;
            }
        }

        r->unk104++;
        gCurWheel = &r->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &r->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &r->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &r->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        r->unkCC = r->unkC8;
        r->unkC8 = 0;
        r->unkE8 = r->vel[0] * gCurRacerInvMtx->m[2][0] + r->vel[1] * gCurRacerInvMtx->m[2][1] + r->vel[2] * gCurRacerInvMtx->m[2][2];
        r->unkEC = r->vel[0] * gCurRacerInvMtx->m[0][0] + r->vel[1] * gCurRacerInvMtx->m[0][1] + r->vel[2] * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(r->unkF8, &gPhysCos);
        r->unkF0 = r->vel[0] * gPhysSin + r->vel[2] * gPhysCos;
        if (r->gear != 0) {
            r->unkF4 = r->rpm * FloatRecipSafe(gCurRacerParams->gear[r->gear].ratio * r->unk2D4) * 0.0017453294f * r->wheel[2].f14;
        } else {
            r->unkF4 = sqrtf(r->vel[0] * r->vel[0] + r->vel[2] * r->vel[2]);
        }
        r->unkE4 *= 0.67f;
    }
    RacerSyncBody(r, gCurRacerBody);
}
