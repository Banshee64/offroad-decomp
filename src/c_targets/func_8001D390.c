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
 *   gCurRacerParams->tyreAdjust per table term (3,300 -> 3,120 raw).
 * - The landing block tests airTime >= 11 first; the sound defaults to 0x3CF
 *   before `if (n < 2)`; gSurfaceLooseFlags is s8 (lb).
 * - Engine torque: the table interpolation times the gear ratio is computed
 *   before gDriveTorque = 0 and the 0x400 tests, then e *= 100/10 in place.
 * - RacerStartSpinOut(r, 1) and RacerWrapAngles(r) take the racer only (m2c's
 *   float arguments were leftover f12 values); func_8005D190 is the sqrtf
 *   fallback of the inline sqrt.s.
 * Left: scheduling/allocation throughout (load order in the weight-transfer
 *   and four-wheel load blocks, the 0.1815/-0.2541 steering clamp that
 *   retail cross-jumps after loading the limit into one register, the
 *   (s32)(float)body->chassisAngle[2] argument), the frame (retail 224 bytes,
 *   saving s0-s8 with &gAxleForce hoisted into s8; here 208), and the per-section variable split
 *   is approximate.
 * 2026-10-22 (pass 33): 1,792/261 -> 654 raw / 140 masked.
 * - k and n are one int local except where both are live (surface index,
 *   loop counter, switch flags); r now gets s1 as in retail.
 * - Loop head: `t = r->steer * 0.8f * steerRange` after the angle copy, stored to
 *   steerAngle after the table lookups (as 8002601C); brake cube as
 *   `b = x * x; b *= x;`.
 * - Gear interpolation: a short temp for c * 0.002f; the rpm delta reuses b;
 *   gDriveTorque = 0 before d; `d = interp; d *= ratio;`; else arm computes the
 *   interpolation into i before clearing flag 0x400; gear factor in b.
 * - gPathBoostVel/80/84 are one RacerVec3 (in-struct: the vel -= stores now block
 *   the next load as in retail).
 * - Suspension: wheel[0] flags &= ~2 after the h2 dot product.
 * - gAxleForce x/z update order picks retail's s8 vs absolute addressing
 *   (x first -> the s8 base; z first -> absolute); front/rear 903FC.x/.z
 *   statement orders.
 * - Float temporaries re-split by a web-renaming climb (p33/a/webs.py: each
 *   def-to-def web renamed to a dead local; host gcc -O2 output identical).
 * Left: float register choices (retail f20 vs f8 in several blocks), the
 *   front axle block's schedule (w loads before the 903FC.x store), and
 *   in-place `w *= 0.67f/0.8f; w *= w;` grip form (retail; masked-neutral
 *   here).
 * 2026-10-22 (pass 34): masked 140 -> 32 (raw 654 -> 817; register-only lines
 * rose because allocation shifted). Structural fixes: wheel positions written
 * out with an outer local (as in 8001ADA4) instead of an inline helper;
 * gSurfaceGripTyreAdj/gSurfaceLooseFlags are const tables; 903FC.z sum computed into a temp
 * before the 881A4 updates, which use gLateralAccel*gTotalAxleForce*0.5f inline;
 * b2/d2/c2 row order; `gFrontWheelLoad0 = gFrontWheelLoad1 = ...` chain order (stops a
 * cross-jump); grip z scaled in place; boost multiplier per arm; swapped
 * gLateralAccel compare; table-index sum through a float local; row0 into j
 * first; ternary clamp test; i2 split product; angle[1] before [2]; scale
 * factor through a local; p/b webs renamed. Verified with a host
 * differential harness (p34/a/semtest.py, 1000 seeds) against the pass-32
 * draft: identical state and call logs. Next: a semtest-gated renaming
 * climb to recover the raw score.
 * 2026-10-23 (pass 35): 817/32 -> 124/3 masked. Semantics-gated renaming
 * climb (p35/d/webs5.py; each accepted rename checked by semtest.py on 300
 * seeds): float and int webs plus fresh locals. Real fix: ParticleSpawnSurface takes
 * two arguments (model, slot; see its matched source), so the calls drop the
 * fake third argument and the wheel flag is a plain temp. Shapes: in-place
 * `q *= -0.91f; gUphillFactor = q;`, surface indices through n, stepwise
 * surface==9 count, `count = r->flags & 0x30` before the wheel flags,
 * `j += D_800881E8` split, `wheel->suspLen > params->frontSuspMax/rearSuspMax` operand order, the
 * spin-angle wrap/abs written into j, spin product through j, m2 * gTotalAxleForce
 * into its own local (sc), axle 2.2f products in short locals with the
 * negation in q, vec scaling grouped before the 903FC.y update, p's clamp web
 * in c, grip squared through j, and `u *= c;` on the limit's line (retail has
 * no line break there). Left: global-alloc swaps among long-lived float
 * locals (d2, j, the -gFrontAxleBaseLoad CSE value, a2), the RacerMoveCollide/E04 result
 * copy (a1/a0 instead of v0), a jump-table kscore artifact.

 * Pass 36 (2026-10-24): 124 -> 71 raw, masked 3 -> 1 (the 1 is the switch
 * jump-table %lo that kscore cannot resolve). Retail-derived shapes: the
 * RacerMoveCollide/80010E04 result goes through its own int `res` (v0, no s0
 * copy); the spin-angle wrap is `b = b < 0 ? b + 360 : 360 - b` (all arms
 * into a temp); `i2 *= i2 * i2; i2 = 1 - i2;` in place; grip squared into
 * j; `if (gDriveTorque >= gRearBrakeTorque)` load order; the gear factor starts
 * `d = 572.95776f; d *= ratio * rpm` (reload puts the constant in d's reg);
 * the third rotated row goes through w before AngleAtan2Lerp. The rest are
 * register choices among long-lived float locals in the front/rear axle and
 * grip blocks, the g2 limit temp, the 2198 product and the tail forwardSpeed
 * clamp; a semtest-gated rename/swap annealer and an exhaustive single-web
 * climb are both at a local optimum here.
 */
/* 2026-10-22 (pass 32): 3,120 -> 1,792 raw (765 -> 261 masked).
 * - Float locals merged into a small reused set (slot-assignment climb over
 *   the per-section temporaries; the original evidently reused a few floats
 *   like 8001ADA4, which keeps retail's f20-f28 roles).
 * - Fixes: surface test is (w0>=3 && w1>=3 && grip<0.95)||(... && grip<0.65)
 *   (draft had w1<3); b *= 0.25f before the angvel[0] branches (one call
 *   after cross-jumping); -vel*k product held in a local before the
 *   RandSigned call; gWheelsDown != 0 arm first with `a = -a` in the else;
 *   spinAngle += x < 0 ? -x : x; count |= ... as separate statements; flag
 *   shift through k; wheel pointers set front then rear around the normal
 *   sums (retail keeps both stores); grip blend duplicated into both arms;
 *   forwardSpeed held in a local; gTotalWheelLoad = -gRearAxleBaseLoad/-gFrontAxleBaseLoad written next
 *   to its += ; rear-axle [2] term computed early into the reused variable.
 * - Left: r/k swap (retail k=s0, r=s1; r's global-alloc priority wins here),
 *   so most raw lines differ only in s0/s1; gAxleForce base-register vs
 *   absolute accesses in a few blocks; sched order in the axle-load blocks. */
/* 2026-10-25 (pass 37): 71 raw -> exact (exact.py: only the jump-table
 * %hi/%lo words, which the build relocates via the kmc-rodata marker).
 * - GCC 2.7 gives each variable one pseudo, so retail's register per web
 *   says which webs share a variable. Every callee-saved float web was
 *   regrouped onto the variable of its retail register (w=f20, b=f22,
 *   c=f24, rx=f26, q=f28; each rename semtest-gated), with j kept separate
 *   (j and b are both f22 but j's rows overlap b's def). Many per-section
 *   names became unused and were dropped.
 * - Front block: the steer-dot j is q; b = r->forwardSpeed for gLocalVel is w;
 *   the rotated row/z (h2/rz) are w in place (`w = j*m20 + w*m22`,
 *   `w = b*s + w*c`). Rear grip block: the limit is b and its square c
 *   (front/rear now alike). The cube factor uses c; the 2056 clamp limit
 *   is a separate local (retail temp f2).
 * - `gEngineTorque = 0.0f;` sits with the gAxleForce zeroing (store order).
 * - gRearAxleForce is computed before gFrontAxleForce (exact.py; kscore masks it).
 * - Zero-init pairs (`b = 0; c = 0;` before the loose-ground loop, `j = 0;
 *   c = 0;` before the contact switch): CSE makes the longer-lived register
 *   canonical and swaps the copy, so retail's b-const/c-copy and
 *   j-const/c-copy need b and j to outlive c. Hence the loose-ground
 *   counters are j (not b) and the per-wheel spin value at the end is j;
 *   c's last use is the wheel[2] product. */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087510 60 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_scene.h"

typedef signed char s8;



typedef struct {
    u8 pad0[0x3C];
    s32 *height;
} Track;

extern s32 RacerMoveCollide(Racer *);
extern s32 RacerMoveCollideGround(Racer *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerWrapAngles(Racer *);
extern void RacerSyncBody(Racer *, RacerBody *);
extern void RacerStartNitro(Racer *);
extern float RacerTopSpeed(Racer *);
extern float RacerRpmPerSpeed(Racer *);
extern float RacerTrackHeadingDiff(Racer *);
extern void RacerStartCrashTask(Racer *);
extern void RacerStartSpinOut(Racer *, s32);
extern s32 MathAngleFromFloat(float *);
extern void ParticleSpawnSurface(Racer *, s32);
extern void ParticleSpawnRandom(Racer *, s32);
extern void WheelFindGround(RacerWheel *);
extern void WheelReprojectPlane(RacerWheel *);
extern void RacerUpdateWheelObj(Racer *);
extern float AngleSinCos(s32, float *);
extern float AngleSinLerp(s32);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, MtxF34 *, MtxF34 *);
extern void MtxEuler(s32 *, MtxF34 *);
extern s32 RandUpToA(s32);
extern float RandSigned(void);
extern void RacerRumblePulse(Racer *, s32);
extern float sqrtf(float);

extern float gIdleRpm;
extern float gFrontScrubSum;
extern float gReciprocals[];
extern MtxF34 *gScratchMtx;
extern MtxF34 *gRacerMatrices;
extern MtxF34 *gRacerInvMtx;
extern MtxF34 **gRacerMtxPtrs;
extern MtxF34 **gRacerInvMtxPtrs;
extern s32 gObjFlagActive;
extern RacerVec3 gSurfaceGrip[];
extern const s8 gSurfaceLooseFlags[];
extern const RacerVec3 gSurfaceGripTyreAdj[];
extern s32 gBitCount2[];
extern float gGearTorqueScale[];
extern float gEngineTorqueCurve[];
extern float gRpmBrakeCurve[];
extern s32 gCrashImpactSounds[];
extern s32 gSpinOutSound;
extern s32 gLandThudSounds[];
extern float gFltMaxDrive;
extern float gAxleRollDrag;
extern float gFrontAxleLoad;
extern float gRearAxleLoad;
extern float gFrontWheelLoad0;
extern float gFrontWheelLoad1;
extern float gRearWheelLoad0;
extern float gRearWheelLoad1;
extern float gAxleGrip;
extern float gAxleGripPeak;
extern float gAxleGripSlide;
extern float gGripSum;
extern float gSteerRadians;
extern RacerVec3 gAxleForce;
extern RacerVec3 gCorneringForce;
extern float gEngineTorque;
extern float gDriveTorque;
extern float gRpmWork;
extern float gFrontBrakeTorque;
extern float gRearBrakeTorque;
extern float gTurnRadius;
extern float gTurnCurvature;
extern float gLateralAccel;
extern float gSideDragForce;
extern float gFwdDragForce;
extern float gFwdDragSum;
extern float D_800881E8;
extern float gYawDelta;
extern float gRearAxleBaseLoad;
extern RacerVec3 gRacerForce;
extern RacerVec3 *gPathEdgeB;
extern s32 gFrontWheelsDown;
extern RacerWheel *gCurWheel;
extern s32 gSlopeEulerAngles[3];
extern float gPhysScratch;
extern s32 gWheelsDown;
extern RacerVec3 *gPathEdgeA;
extern RacerParams *gCurRacerParams;
extern s32 gFrameParity;
extern float gWheel1GripLoad;
extern float gWheel2GripLoad;
extern float gFrontAxleBaseLoad;
extern s32 gRearWheelsDownPrev;
extern RacerVec3 gLocalVel;
extern float gWheel3Load;
extern float gPathBoostSpeed;
extern float gRearWheelsDownRecip;
extern float gTotalLoadRecip;
extern float gWheel2Penetration;
extern MtxF34 *gCurRacerInvMtx;
extern RacerVec3 gAvgWheelNormal;
extern float gPhysSin;
extern float gWheel0GripLoad;
extern float gPhysCos;
extern RacerWheel *gCurWheelPair;
extern float gInvContacts;
extern float gWheelForce3;
extern float gFrontAxleForce;
extern float gRearAxleForce;
extern float gUphillFactor;
extern float gWheelLoad2;
extern RacerVec3 gRacerGroundNormal;
extern MtxF34 *gCurRacerMtx;
extern Track *gCurPath;
extern float gWheelLoad1;
extern RacerVec3 gBodyTorque;
extern s32 gPrevFrontContacts;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float gWheelSink0;
extern float gInvFrontContacts;
extern s32 gPrevContacts;
extern s32 gRearContacts;
extern float gWheelSink1;
extern float gTotalAxleForce;
extern float gTotalWheelLoad;
extern float gWheelLoad0;
extern float gWheelSink2;
extern RacerBody *gCurRacerBody;
extern RacerVec3 gPathBoostVel;


/* Rebuild the body angles and orientation matrices from the racer state. */
static __inline__ void UpdateOrientation(Racer *r)
{
    gCurRacerBody->angle[0] = MathAngleFromFloat(&r->angle[0]);
    gCurRacerBody->angle[1] = MathAngleFromFloat(&r->angle[1]);
    gCurRacerBody->angle[2] = MathAngleFromFloat(&r->angle[2]);
    r->heading = AngleAtan2Lerp(r->vel.x, r->vel.z);
    MtxEulerTransAndInv(gCurRacerBody->angle, &r->pos.x, gCurRacerMtx, gCurRacerInvMtx);
    gRacerMtxPtrs[r->index] = gCurRacerMtx;
    gRacerInvMtxPtrs[r->index] = gCurRacerInvMtx;
}

/* Player racer physics: gPhysicsSubsteps sub-steps of engine, steering, axle
   loads, tyre friction, suspension, integration and ground contact. */
void RacerPhysicsDrive(Racer *r)
{
    s32 fr7;
    s32 fr6;
    float fr5;
    float fr4;
    float fr3;
    float fr2;
    float tq;
    float fr1;
    float fr0;
    float boost;
    s32 count;
    s32 k;
    s32 k2;
    s32 n;
    float b;
    float c;
    float rx;
    float j;
    float o;
    float spd;
    float q;
    float w;
    float rev;
    float e2;
    float lat;
    float g2;
    float slip;
    float i2;
    float ax2;
    float o2;
    float bscale;
    float sc;
    s32 res;
    float a3;
    float dz3;

    boost = r->boost;
    if (r->shiftBoostTimer > 0) {
        boost += r->shiftBoostTimer * 0.02f;
        r->shiftBoostTimer--;
    }
    gCurRacerParams = r->params;
    gCurRacerBody = r->body;
    gCurRacerMtx = &gRacerMatrices[r->index];
    gCurRacerInvMtx = &gRacerInvMtx[r->index];
    if (r->flags & 0x10000000) {
        RacerStartNitro(r);
    }
    for (count = gPhysicsSubsteps; count > 0; count--) {
        gYawDelta = r->angle[1];
        tq = r->steer * 0.8f * gCurRacerParams->steerRange;
        gPrevFrontContacts = gBitCount2[r->prevGroundedWheels & 3];
        gRearWheelsDownPrev = gBitCount2[(r->prevGroundedWheels >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[r->groundedWheels & 3];
        gRearContacts = gBitCount2[(r->groundedWheels >> 2) & 3];
        r->steerAngle = tq;
        gWheelsDown = gFrontWheelsDown + gRearContacts;
        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            gInvContacts = gFltMaxDrive;
            gInvFrontContacts = gFltMaxDrive;
            gRearWheelsDownRecip = gFltMaxDrive;
        }
        if (r->brake >= 0.05f) {
            b = r->brake * r->brake;
            b *= r->brake;
            gFrontBrakeTorque = b * 5500.0f;
            gRearBrakeTorque = gFrontBrakeTorque;
        } else {
            gFrontBrakeTorque = 0.0f;
            gRearBrakeTorque = 0.0f;
        }
        gCurWheel = &r->wheel[2];
        if (r->gear > 0) {
            gRpmWork = r->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[r->gear - 1] * r->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else if (r->gear == -1) {
            gRpmWork = r->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[0] * -1.5f * r->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else {
            gRpmWork = r->throttle * 8000.0f;
        }
        b = r->throttle * 8000.0f;
        r->wheelRpm = r->wheelRpm * 0.75f + gRpmWork * 0.25f;
        gRpmWork = r->wheelRpm;
        c = b - gRpmWork;
        if (r->gear == 1) {
            if ((gRpmWork < 2500.0f) & (c > 0.0f)) {
                if (c < 2000.0f) {
                    c = b;
                } else {
                    c = gRpmWork + 2000.0f;
                }
            } else if ((gRpmWork < 4500.0f) & (c > 0.0f)) {
                if (gRpmWork + c < 4500.0f) {
                    c = b;
                } else {
                    c = 4500.0f;
                }
            } else {
                c = gRpmWork;
            }
            if (c > 8000.0f) {
                c = 8000.0f;
            }
        } else {
            c = gRpmWork;
            if (c < 750.0f) {
                c = 750.0f;
            }
        }
        if (c > 8000.0f) {
            c = 8000.0f;
        }
        rev = c * 0.002f;
        k = rev;
        c = rev - k;
        if (r->gear > 0) {
            if ((r->groundedWheels & 0xC) && (b = gRpmWork - b) > 0.0f) {
                gDriveTorque = 0.0f;
                c = gRpmBrakeCurve[k] * (1.0f - c) + gRpmBrakeCurve[k + 1] * c;
                c *= gCurRacerParams->gearRatio[r->gear - 1];
                if (gRpmBrakeCurve[k + 1] == 0.0f) {
                    r->flags &= ~0x400;
                }
                if (r->flags & 0x400) {
                    c *= 100.0f;
                } else {
                    c *= 10.0f;
                }
                if (b < 1000.0f) {
                    b *= 0.001f;
                    r->flags &= ~0x400;
                    c *= b;
                }
                gRearBrakeTorque += c;
            } else {
                tq = gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c;
                r->flags &= ~0x400;
                gEngineTorque = gCurRacerParams->engineTorque * tq;
                if (r->throttle < 0.05f) {
                    gEngineTorque *= 0.0f;
                }
                b = gGearTorqueScale[r->gear] * gCurRacerParams->gearRatio[r->gear - 1];
                gDriveTorque = r->torqueScale * gEngineTorque * b;
                if (r->flags & 0x400000) {
                    gDriveTorque *= 1.33f;
                }
                if (r->flags & 0x2000) {
                    gRpmWork = 750.0f;
                    r->rpm -= 1000.0f;
                }
                if (r->shiftBoostTimer != 0) {
                    r->rpm += r->shiftBoostTimer * 30;
                }
            }
        } else if (r->gear == -1) {
            gEngineTorque = gCurRacerParams->engineTorque * (gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c);
            if (r->throttle < 0.05f) {
                gEngineTorque = 0.0f;
            }
            gDriveTorque = r->torqueScale * -1.5f * gCurRacerParams->gearRatio[0] * gEngineTorque;
        } else {
            gDriveTorque = 0.0f;
        }
        if (gCurWheel->flags & 0x10) {
            if (gRearContacts != 0) {
                gRpmWork = 100.0f;
            } else {
                gRpmWork = 200.0f;
            }
        } else if ((gCurWheel->flags & 0x20) && (gCurWheel->spin == 0.0f || gRearContacts == 0)) {
            if (gRearContacts != 0) {
                gRpmWork = -100.0f;
            } else {
                gRpmWork = -200.0f;
            }
        } else {
            if (gRpmWork < 750.0f) {
                gRpmWork = r->throttle * 8000.0f;
            }
            gRpmWork = (gRpmWork - r->rpm) * 0.125f;
        }
        r->rpm += gRpmWork;
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < gIdleRpm) {
            r->rpm = gIdleRpm;
        }
        if (r->flags & 0x10) {
            gDriveTorque = 0.0f;
        }
        gFwdDragForce = r->forwardSpeed * 0.00175f * r->forwardSpeed;
        if (r->forwardSpeed < 0.0f) {
            gFwdDragForce = -gFwdDragForce;
        }
        if (r->groundedWheels == 0) {
            gFwdDragForce *= 0.5f;
        }
        gFwdDragForce *= gCurRacerParams->dragScale;
        gSideDragForce = r->sideSpeed * 0.00175f * r->sideSpeed;
        if (r->sideSpeed < 0.0f) {
            gSideDragForce = -gSideDragForce;
        }
        gSteerRadians = r->steerAngle * 1.4629181e-9f;
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && gSteerRadians != 0.0f) {
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gTurnRadius = FloatRecipSafe(gTurnCurvature);
            b = r->forwardSpeed;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 273.77777f) {
                b = 273.77777f;
            }
            gLateralAccel = b * b * gTurnCurvature;
        } else {
            gTurnCurvature = 0.0f;
            gLateralAccel = 0.0f;
            gTurnRadius = gFltMaxDrive;
        }
        if (gLateralAccel > r->latAccel) {
            r->latAccel = r->latAccel * 0.9f + gLateralAccel * 0.1f;
        } else {
            r->latAccel = r->latAccel * 0.4f + gLateralAccel * 0.6f;
        }

        /* Steering load split. */
        if (__builtin_abs(gCurRacerBody->angle[0]) <= 0x3FFFFFFF) {
            j = gCurRacerBody->chassisAngle[0] * 0.75f;
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
            j = r->longAccel;
            if (j > 0.55f) {
                j = 0.55f;
            } else if (j < -0.77f) {
                j = -0.77f;
            }
            c = r->speed * 0.0036525426f;
            if (c > 1.0f) {
                c = 1.0f;
            }
            c = (r->gripScale - 0.9f) * (c * 0.8f + 0.2f) + 1.0f;
            if (j > 0.18150002f) {
                j = c * (j - 0.18150002f) + 0.18150002f;
            } else if (j < -0.2541f) {
                j = c * (j - -0.2541f) + -0.2541f;
            }
            b = j * (-gCurRacerParams->bodyMass * 3.0f * gCurRacerParams->cgHeight * gPhysCos);
            gFrontAxleLoad = (gTotalWheelLoad * (-gCurRacerParams->rearAxleZ * gPhysCos - gCurRacerParams->cgHeight * gPhysSin) - b) * gCurRacerParams->invWheelbase;
            gRearAxleLoad = (gTotalWheelLoad * (gCurRacerParams->frontAxleZ * gPhysCos + gCurRacerParams->cgHeight * gPhysSin) + b) * gCurRacerParams->invWheelbase;
        } else {
            gFrontAxleLoad = gRearAxleLoad = -gCurRacerParams->bodyMass * 1.1f * 0.5f;
        }
        if (__builtin_abs(gCurRacerBody->angle[2]) <= 0x3FFFFFFF) {
            gRearAxleForce = -gRearAxleLoad * 0.91f;
            gFrontAxleForce = -gFrontAxleLoad * 0.91f;
            j = gCurRacerBody->chassisAngle[2];
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            o = gPhysCos * 0.5f;
            c = gCurRacerParams->cgHeight * gCurRacerParams->frontGrip * gPhysSin;
            b = r->latAccel * r->gripScale * gCurRacerParams->cgHeight * gPhysCos * gFrontAxleForce * gCurRacerParams->frontGrip;
            gFrontWheelLoad0 = gFrontAxleLoad * (o + c) - b;
            gFrontWheelLoad1 = gFrontAxleLoad * (o - c) + b;
            c = gCurRacerParams->cgHeight * gCurRacerParams->rearGrip * gPhysSin;
            b = r->latAccel * r->gripScale * gCurRacerParams->cgHeight * gPhysCos * gRearAxleForce * gCurRacerParams->rearGrip;
            gRearWheelLoad0 = gRearAxleLoad * (o + c) - b;
            gRearWheelLoad1 = gRearAxleLoad * (o - c) + b;
        } else {
            gFrontWheelLoad0 = gFrontWheelLoad1 = gFrontAxleBaseLoad * 0.5f;
            gRearWheelLoad0 = gRearWheelLoad1 = gRearAxleBaseLoad * 0.5f;
        }

        /* Mean ground normal under the four wheels. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
        gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
        gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
        gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
        gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
        gAvgWheelNormal.x *= 0.25f;
        gAvgWheelNormal.y *= 0.25f;
        gAvgWheelNormal.z *= 0.25f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[1], &gPhysCos);
        gCorneringForce.x = gLateralAccel * 0.599991f * gPhysCos;
        gCorneringForce.y = 0.0f;
        gCorneringForce.z = gLateralAccel * -0.599991f * gPhysSin;
        q = gCorneringForce.x * gAvgWheelNormal.x + gAvgWheelNormal.y * gCorneringForce.y + gCorneringForce.z * gAvgWheelNormal.z;
        if (q < 0.0f) {
            q *= -0.91f;
            gUphillFactor = q;
            gFrontWheelLoad0 += q * gFrontWheelLoad0;
            gFrontWheelLoad1 += q * gFrontWheelLoad1;
            gRearWheelLoad0 += q * gRearWheelLoad0;
            gRearWheelLoad1 += q * gRearWheelLoad1;
        } else {
            gUphillFactor = 0.0f;
        }
        if (gFrontWheelLoad0 > 0.0f) {
            gFrontWheelLoad0 = 0.0f;
        }
        if (gFrontWheelLoad1 > 0.0f) {
            gFrontWheelLoad1 = 0.0f;
        }
        if (gRearWheelLoad0 > 0.0f) {
            gRearWheelLoad0 = 0.0f;
        }
        if (gRearWheelLoad1 > 0.0f) {
            gRearWheelLoad1 = 0.0f;
        }
        gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
        gFrontAxleLoad = gFrontWheelLoad0 + gFrontWheelLoad1;
        gRearAxleLoad = gRearWheelLoad0 + gRearWheelLoad1;
        if (gFrontAxleLoad + gRearAxleLoad < gTotalWheelLoad * 6.0f) {
            b = gTotalWheelLoad * 6.0f * FloatRecipSafe(gFrontAxleLoad + gRearAxleLoad);
            gFrontWheelLoad0 *= b;
            gFrontWheelLoad1 *= b;
            gRearWheelLoad0 *= b;
            gRearWheelLoad1 *= b;
        }

        /* Throttle/steer weight transfer onto the four wheels. */
        b = r->longAccel * 0.455f;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -0.9f) {
            b = -0.9f;
        }
        c = r->forwardSpeed * 0.0036525426f;
        if (c > 1.0f) {
            c = 1.0f;
        } else if (c < -1.0f) {
            c = -1.0f;
        }
        if (b < 0.0f) {
            c *= b + 1.0f;
        }
        b += c;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -1.0f) {
            b = -1.0f;
        }
        gFrontAxleBaseLoad = gTotalWheelLoad * 0.0f + (1.0f - b) * 0.5f * gTotalWheelLoad;
        gRearAxleBaseLoad = gTotalWheelLoad - gFrontAxleBaseLoad;
        gWheelLoad0 = gFrontAxleBaseLoad * 0.5f;
        gWheelLoad1 = gWheelLoad0;
        gWheelLoad2 = gRearAxleBaseLoad * 0.5f;
        gWheel3Load = gWheelLoad2;
        gWheelLoad0 = r->wheelLoad[0] * 0.75f + gWheelLoad0 * 0.25f;
        gWheelLoad1 = r->wheelLoad[1] * 0.75f + gWheelLoad1 * 0.25f;
        gWheelLoad2 = r->wheelLoad[2] * 0.75f + gWheelLoad2 * 0.25f;
        gWheel3Load = r->wheelLoad[3] * 0.75f + gWheel3Load * 0.25f;
        r->wheelLoad[0] = gWheelLoad0;
        r->wheelLoad[1] = gWheelLoad1;
        r->wheelLoad[2] = gWheelLoad2;
        r->wheelLoad[3] = gWheel3Load;
        gWheel0GripLoad = -gWheelLoad0 * 0.91f;
        gWheel1GripLoad = -gWheelLoad1 * 0.91f;
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        gRearAxleBaseLoad = -gRearAxleForce * 1.1f;
        gTotalLoadRecip = FloatRecipSafe(gTotalAxleForce);
        j = r->grip[0] * r->grip[0];
        gLateralAccel *= j * 0.75f + 0.25f;
        gCorneringForce.x = gLateralAccel * gPhysCos;
        gCorneringForce.y = 0.0f;
        gCorneringForce.z = -gLateralAccel * gPhysSin;
        gRacerForce.x = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[0][0];
        gRacerForce.y = 0.0f;
        gRacerForce.z = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[2][0];
        gRacerForce.x -= gSideDragForce * gCurRacerMtx->m[0][0] + gFwdDragForce * gCurRacerMtx->m[0][2];
        gRacerForce.z -= gSideDragForce * gCurRacerMtx->m[2][0] + gFwdDragForce * gCurRacerMtx->m[2][2];
        if (r->vel.y < 0.0f) {
            if (r->airTime >= 5) {
                if (r->vel.y < -273.77777f) {
                    r->vel.y = -273.77777f;
                }
            }
        }
        gBodyTorque.x = 0.0f;
        gBodyTorque.y = 0.0f;
        gBodyTorque.z = 0.0f;
        gFwdDragSum = 0.0f;
        if (gFwdDragForce > 0.0f) {
            gFwdDragSum += gFwdDragForce;
        }
        gGripSum = 0.0f;
        D_800881E8 = 0.0f;

        /* Front axle. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gAxleGripPeak = 0.0f;
            gAxleGripSlide = 0.0f;
            gAxleRollDrag = 0.0f;
            gPhysScratch = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal.x;
                gRacerGroundNormal.y += gCurWheel->normal.y;
                gRacerGroundNormal.z += gCurWheel->normal.z;
                c = -gCurWheel->suspLen * gCurRacerParams->frontSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->frontHalfTrack;
                } else {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->frontMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gBodyTorque.z -= q * gCurRacerParams->frontHalfTrack;
                }
            } else {
                fr1 = gFrontWheelLoad0 * 0.91f;
                gRacerForce.y += (fr1 - gCurRacerParams->frontMass) * 1.375f;
                q = (fr1 - 2.0f * gCurRacerParams->frontMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= q * gCurRacerParams->frontHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                c = -gCurWheelPair->suspLen * gCurRacerParams->frontSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->frontHalfTrack;
                } else {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->frontMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gBodyTorque.z += q * gCurRacerParams->frontHalfTrack;
                }
            } else {
                fr2 = gFrontWheelLoad1 * 0.91f;
                gRacerForce.y += (fr2 - gCurRacerParams->frontMass) * 1.375f;
                q = (fr2 - 2.0f * gCurRacerParams->frontMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += q * gCurRacerParams->frontHalfTrack;
            }
            bscale = gInvFrontContacts;
            gRacerGroundNormal.x *= bscale;
            gRacerGroundNormal.y *= bscale;
            gRacerGroundNormal.z *= bscale;
            gAxleGripPeak *= bscale;
            gAxleGripSlide *= bscale;
            gAxleRollDrag *= bscale;
            gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            gPhysSin = AngleSinCosLerp(r->steerAngle, &gPhysCos);
            rx = r->sideSpeed + r->angVel.y * gCurRacerParams->frontAxleZ;
            w = r->forwardSpeed;
            gLocalVel.x = rx * gPhysCos - w * gPhysSin;
            gLocalVel.z = rx * gPhysSin + w * gPhysCos;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gPhysScratch = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gFrontAxleForce;
            }
            q = r->vel.x * gRacerGroundNormal.x + r->vel.y * gRacerGroundNormal.y + r->vel.z * gRacerGroundNormal.z;
            if (q < 0.0f) {
                gPhysScratch -= q * gFrontAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            gRacerForce.y += (gFrontWheelLoad0 + gFrontWheelLoad1) * gRacerGroundNormal.y;
            gTotalWheelLoad = -gFrontAxleBaseLoad;
            gTotalWheelLoad += gFrontWheelsDown * gCurRacerParams->frontMass * 1.1f;
            j = gTotalWheelLoad * gRacerGroundNormal.x;
            w = gTotalWheelLoad * gRacerGroundNormal.z;
            b = j * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = j * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            w = j * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            rx = b * gPhysCos - w * gPhysSin;
            w = b * gPhysSin + w * gPhysCos;
            if (gCurWheel->spin != 0.0f) {
                b = rx * gPhysCos + w * gPhysSin;
            } else {
                b = 0.0f;
            }
            gRacerForce.x += b * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            dz3 = b * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            gAxleForce.z += w * gPhysCos - rx * gPhysSin;
            gAxleForce.x -= gLateralAccel * gTotalAxleForce * 0.5f * gPhysCos;
            gAxleForce.z += gLateralAccel * gTotalAxleForce * 0.5f * gPhysSin;
            gRacerForce.z += dz3;
            if (r->grip[0] < 0.95f) {
                gAxleGrip = r->grip[0] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            rx = r->grip[0] * gLocalVel.x * gFrontAxleForce;
            gGripSum += gAxleGrip;
            b = gTotalWheelLoad * gAxleGrip;
            if (rx < 0.0f) {
                b = -b;
                if (b < rx) {
                    b = rx;
                }
            } else if (rx > 0.0f) {
                if (rx < b) {
                    b = rx;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.x -= b * gPhysCos;
            gAxleForce.z += b * gPhysSin;
            w = gLocalVel.z * gFrontAxleForce;
            if (gFrontBrakeTorque > 0.0f) {
                w += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gFrontBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->radius) + gTotalWheelLoad * gAxleRollDrag;
            }
            if (w < 0.0f) {
                b = -b;
                if (b < w) {
                    b = w;
                }
            } else if (w > 0.0f) {
                if (w < b) {
                    b = w;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.x -= b * gPhysSin;
            gAxleForce.z -= b * gPhysCos;
            rx = gAxleForce.x * 0.67f;
            rx *= rx;
            w = gAxleForce.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = gPhysScratch * gAxleGrip * boost;
            c = b * b;
            if (rx + w < c) {
                if (r->grip[0] >= 0.95f) {
                    r->grip[0] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[0] = b * r->grip[0] + (1.0f - b);
                    if (r->grip[0] > 1.0f) {
                        r->grip[0] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && r->grip[0] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && r->grip[0] < 0.65f)) {
                    if (gAxleForce.z < 0.0f) {
                        gCurWheel->flags |= 0x20;
                        gCurWheelPair->flags |= 0x20;
                    }
                    if (w * 1.5f <= rx) {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                    } else if (rx * 1.5f <= w) {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    } else {
                        gCurWheel->flags |= 0xC;
                        gCurWheelPair->flags |= 0xC;
                    }
                }
            } else {
                fr3 = sqrtf(rx + w);
                c = b * FloatRecipSafe(fr3);
                if (r->grip[0] < c) {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[0] = b * r->grip[0] + (1.0f - b) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    r->grip[0] = b * r->grip[0] + (1.0f - b) * c;
                }
                if (gAxleForce.z < 0.0f) {
                    gCurWheel->flags |= 0x20;
                    gCurWheelPair->flags |= 0x20;
                }
                if (w * 1.5f <= rx) {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                } else if (rx * 1.5f <= w) {
                    gCurWheel->flags |= 8;
                    gCurWheelPair->flags |= 8;
                } else {
                    gCurWheel->flags |= 0xC;
                    gCurWheelPair->flags |= 0xC;
                }
                gAxleForce.x *= c;
                gAxleForce.z *= c;
            }
            gEngineTorque -= gAxleForce.z;
            if (gEngineTorque < 0.0f) {
                gEngineTorque = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->frontWheelInertia * FloatRecipSafe(gCurWheel->radius) + gEngineTorque;
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->radius);
                if (w < 0.0f) {
                    b = -b;
                } else if (w == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < w) {
                        b = w;
                    }
                } else if (b > 0.0f) {
                    if (w < b) {
                        b = w;
                    }
                }
                gEngineTorque -= b;
            }
            j = gEngineTorque * gCurWheel->radius * gCurRacerParams->frontTorqueSplit * 0.5f;
            gCurWheel->spin += j * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            gRacerForce.x += gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y += gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z += gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.z * gCurRacerMtx->m[2][2];
            if (gAxleForce.z < 0.0f) {
                gFwdDragSum -= gAxleForce.z;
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
            fr0 = gCurRacerParams->frontMass * 2.2f;
            o2 = gFrontWheelLoad0 + gFrontWheelLoad1 - fr0;
            gPhysScratch = fr0;
            gRacerForce.y += o2 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x += o2 * gCurRacerParams->wheelbase;
            } else {
                q = -fr0;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            b = gFrontBrakeTorque * gCurRacerParams->frontTorqueSplit * 0.5f;
            if (w < 0.0f) {
                b = -b;
            } else if (w == 0.0f) {
                b = 0.0f;
            }
            if (b < 0.0f) {
                if (b < w) {
                    b = w;
                }
            } else if (b > 0.0f) {
                if (w < b) {
                    b = w;
                }
            }
            gCurWheel->spin -= b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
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
            gAxleGripPeak = 0.0f;
            gAxleGripSlide = 0.0f;
            gAxleRollDrag = 0.0f;
            gPhysScratch = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal.x;
                gRacerGroundNormal.y += gCurWheel->normal.y;
                gRacerGroundNormal.z += gCurWheel->normal.z;
                c = -gCurWheel->suspLen * gCurRacerParams->rearSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->rearHalfTrack;
                } else {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->rearMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gBodyTorque.z -= q * gCurRacerParams->rearHalfTrack;
                }
            } else {
                fr4 = gRearWheelLoad0 * 0.91f;
                gRacerForce.y += (fr4 - gCurRacerParams->rearMass) * 1.375f;
                q = (fr4 - 2.0f * gCurRacerParams->rearMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= q * gCurRacerParams->rearHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                c = -gCurWheelPair->suspLen * gCurRacerParams->rearSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->rearHalfTrack;
                } else {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->rearMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gBodyTorque.z += q * gCurRacerParams->rearHalfTrack;
                }
            } else {
                fr5 = gRearWheelLoad1 * 0.91f;
                gRacerForce.y += (fr5 - gCurRacerParams->rearMass) * 1.375f;
                q = (fr5 - 2.0f * gCurRacerParams->rearMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += q * gCurRacerParams->rearHalfTrack;
            }
            spd = gRearWheelsDownRecip;
            gRacerGroundNormal.x *= spd;
            gRacerGroundNormal.y *= spd;
            gRacerGroundNormal.z *= spd;
            gAxleGripPeak *= spd;
            gAxleGripSlide *= spd;
            gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            gLocalVel.x = r->sideSpeed + r->angVel.y * gCurRacerParams->rearAxleZ;
            gLocalVel.z = r->forwardSpeed;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gAxleRollDrag *= spd;
            gPhysScratch = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            q = r->vel.x * gRacerGroundNormal.x + r->vel.y * gRacerGroundNormal.y + r->vel.z * gRacerGroundNormal.z;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            if (r->grip[1] < 0.95f) {
                gAxleGrip = r->grip[1] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            gRacerForce.y += (gRearWheelLoad0 + gRearWheelLoad1) * gRacerGroundNormal.y;
            gTotalWheelLoad = -gRearAxleBaseLoad;
            gTotalWheelLoad += gRearContacts * gCurRacerParams->rearMass * 1.1f;
            b = gTotalWheelLoad * gRacerGroundNormal.x;
            w = gTotalWheelLoad * gRacerGroundNormal.z;
            rx = b * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = b * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            gGripSum += gAxleGrip;
            w = b * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            if (gCurWheel->spin == 0.0f) {
                rx = 0.0f;
            }
            gRacerForce.x += rx * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            gRacerForce.z += rx * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            gAxleForce.z += w;
            b = gDriveTorque * FloatRecipSafe(gCurWheel->radius);
            gAxleForce.z += b;
            rx = r->grip[1] * gLocalVel.x * gRearAxleForce;
            gEngineTorque += b;
            b = gTotalWheelLoad * gAxleGrip;
            if (rx < 0.0f) {
                b = -b;
                if (b < rx) {
                    b = rx;
                }
            } else if (rx > 0.0f) {
                if (rx < b) {
                    b = rx;
                }
            } else {
                b = 0.0f;
            }
            g2 = gLocalVel.z * gRearAxleForce;
            gAxleForce.x -= b;
            if (gRearBrakeTorque > 0.0f) {
                g2 += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gRearBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->radius) + gTotalWheelLoad * gAxleRollDrag;
            }
            if (g2 < 0.0f) {
                b = -b;
                if (b < g2) {
                    b = g2;
                }
            } else if (g2 > 0.0f) {
                if (g2 < b) {
                    b = g2;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.z -= b;
            gAxleForce.x -= gLateralAccel * gTotalAxleForce * 0.5f;
            rx = gAxleForce.x * 0.67f;
            rx *= rx;
            w = gAxleForce.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = gPhysScratch * gAxleGrip * boost;
            if (r->flags & 0x800000) {
                b *= 0.67f;
            } else if (r->flags & 0x400000) {
                b *= 2.5f;
            }
            c = b * b;
            if (rx + w < c) {
                if (r->grip[1] >= 0.95f) {
                    r->grip[1] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[1] = b * r->grip[1] + (1.0f - b);
                    if (r->grip[1] > 1.0f) {
                        r->grip[1] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && r->grip[1] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && r->grip[1] < 0.65f)) {
                    if (gAxleForce.z < 0.0f) {
                        gCurWheel->flags |= 0x20;
                        gCurWheelPair->flags |= 0x20;
                    }
                    if (w * 1.5f <= rx) {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                    } else if (rx * 1.5f <= w) {
                        if (gAxleForce.z > 0.0f) {
                            gCurWheel->flags |= 0x18;
                            gCurWheelPair->flags |= 0x18;
                        } else {
                            gCurWheel->flags |= 8;
                            gCurWheelPair->flags |= 8;
                        }
                    } else {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                        if (gAxleForce.z > 0.0f) {
                            gCurWheel->flags |= 0x18;
                            gCurWheelPair->flags |= 0x18;
                        } else {
                            gCurWheel->flags |= 8;
                            gCurWheelPair->flags |= 8;
                        }
                    }
                }
            } else {
                slip = sqrtf(rx + w);
                c = b * FloatRecipSafe(slip);
                if (r->grip[1] < c) {
                    j = 0.98f - (boost - 1.0f) * 0.1f;
                    r->grip[1] = j * r->grip[1] + (1.0f - j) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    r->grip[1] = b * r->grip[1] + (1.0f - b) * c;
                }
                if (gAxleForce.z < 0.0f) {
                    gCurWheel->flags |= 0x20;
                    gCurWheelPair->flags |= 0x20;
                }
                if (w * 1.5f <= rx) {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                } else if (rx * 1.5f <= w) {
                    if (gAxleForce.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                } else {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                    if (gAxleForce.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                }
                gAxleForce.x *= c;
                gAxleForce.z *= c;
            }
            gEngineTorque -= gAxleForce.z;
            if (gEngineTorque < 0.0f) {
                gEngineTorque = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                g2 = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->rearWheelInertia * FloatRecipSafe(gCurWheel->radius) + gEngineTorque;
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->radius);
                if (g2 < 0.0f) {
                    b = -b;
                } else if (g2 == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < g2) {
                        b = g2;
                    }
                } else if (b > 0.0f) {
                    if (g2 < b) {
                        b = g2;
                    }
                }
                gEngineTorque -= b;
            }
            b = gEngineTorque * gCurWheel->radius * gCurRacerParams->rearTorqueSplit * 0.5f;
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            if (((gCurWheel->flags >> 4) & 1) & (b > 0.0f)) {
                if (r->gear > 0) {
                    c = 572.95776f;
                    c *= gCurRacerParams->gearRatio[r->gear - 1] * r->driveRatio;
                    gRpmWork = gLocalVel.z * FloatRecipSafe(gCurWheel->radius) * c;
                    if (gRpmWork >= 4500.0f) {
                        gCurWheel->flags &= ~0x18;
                        gCurWheelPair->flags &= ~0x18;
                    }
                }
            }
            gRacerForce.x += gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y += gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z += gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.z * gCurRacerMtx->m[2][2];
        } else {
            if (r->grip[1] >= 0.95f) {
                r->grip[1] = 1.0f;
            } else {
                r->grip[1] = r->grip[1] * 0.98f + (1.0f - 0.98f);
                if (r->grip[1] > 1.0f) {
                    r->grip[1] = 1.0f;
                }
            }
            ax2 = gCurRacerParams->rearMass * 2.2f;
            a3 = gRearWheelLoad0 + gRearWheelLoad1 - ax2;
            gPhysScratch = ax2;
            gRacerForce.y += a3 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x -= a3 * gCurRacerParams->wheelbase;
            } else {
                q = -ax2;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            if (gDriveTorque >= gRearBrakeTorque) {
                if (gDriveTorque > 0.0f) {
                    gCurWheel->flags |= 0x10;
                    gCurWheelPair->flags |= 0x10;
                }
                b = (gDriveTorque - gRearBrakeTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
            } else {
                gCurWheel->flags |= 0x20;
                gCurWheelPair->flags |= 0x20;
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
                b = (gRearBrakeTorque - gDriveTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
                if (w < 0.0f) {
                    b = -b;
                } else if (w == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < w) {
                        b = w;
                    }
                } else if (b > 0.0f) {
                    if (w < b) {
                        b = w;
                    }
                }
                b = -b;
            }
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
        }

        /* Yaw damping from the tyre grip difference. */
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && !(r->flags & 0x10)) {
            gGripSum *= 0.5f;
            r->angVel.y *= 1.0f - gGripSum * 0.08f;
            b = r->grip[0] - r->grip[1];
            if (b > 0.0f) {
                b *= r->steer * 0.005f;
                if (r->forwardSpeed > 0.0f) {
                    r->angVel.y += b;
                } else {
                    r->angVel.y -= b;
                }
                if (r->angVel.y > 0.18f) {
                    r->angVel.y = 0.18f;
                }
                if (r->angVel.y < -0.18f) {
                    r->angVel.y = -0.18f;
                }
            }
            j = r->grip[0] * r->grip[0];
            gSteerRadians *= j * 0.75f + 0.25f;
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gSteerRadians = -gPhysicsStep * r->forwardSpeed * gTurnCurvature * 6.8356525e8f;
            r->angle[1] += gSteerRadians;
        }
        if (gWheelsDown != 0) {
            if ((r->flags & 2) && gFrontWheelsDown != 0) {
                gPhysSin = AngleSinCosLerp(r->steerAngle, &gPhysCos);
                gRacerGroundNormal.x = gCurRacerMtx->m[0][0] * gPhysCos - gCurRacerMtx->m[0][2] * gPhysSin;
                gRacerGroundNormal.y = gCurRacerMtx->m[1][0] * gPhysCos - gCurRacerMtx->m[1][2] * gPhysSin;
                gRacerGroundNormal.z = gCurRacerMtx->m[2][0] * gPhysCos - gCurRacerMtx->m[2][2] * gPhysSin;
                if (r->groundedWheels & 1) {
                    gCurWheel = &r->wheel[0];
                    j = gCurWheel->normal.x * gRacerGroundNormal.x + gCurWheel->normal.y * gRacerGroundNormal.y + gCurWheel->normal.z * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    gFrontScrubSum += j * 1.4142271f;
                }
                if (r->groundedWheels & 2) {
                    gCurWheel = &r->wheel[1];
                    j = gCurWheel->normal.x * gRacerGroundNormal.x + gCurWheel->normal.y * gRacerGroundNormal.y + gCurWheel->normal.z * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    gFrontScrubSum += j * 1.4142271f;
                }
            }
            if (gWheelsDown < 3) {
                j = gAvgWheelNormal.x * gCurRacerInvMtx->m[0][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[0][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[0][2];
                q = gAvgWheelNormal.x * gCurRacerInvMtx->m[1][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[1][2];
                w = gAvgWheelNormal.x * gCurRacerInvMtx->m[2][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[2][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[2][2];
                j = AngleSinLerp(AngleAtan2Lerp(j, q));
                c = AngleSinLerp(AngleAtan2Lerp(w, q));
                q = (gCurRacerParams->bodyMass + gCurRacerParams->frontMass + gCurRacerParams->rearMass) * 0.66f;
                if (j > 0.0f) {
                    if (!(r->groundedWheels & 5) && gBodyTorque.z <= 0.0f) {
                        gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                    }
                } else if (j < 0.0f && !(r->groundedWheels & 0xA) && gBodyTorque.z >= 0.0f) {
                    gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                }
                if (c > 0.0f) {
                    if (!(r->groundedWheels & 3) && gBodyTorque.x >= 0.0f) {
                        gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                    }
                } else if (c < 0.0f && !(r->groundedWheels & 0xC) && gBodyTorque.x <= 0.0f) {
                    gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                }
            }
        } else {
            if ((r->angVel.x < 0.0f) == (gBodyTorque.x < 0.0f)) {
                gBodyTorque.x *= 0.5f;
            } else if (r->angVel.x > 0.0f) {
                j = gCurRacerParams->pitchDamping * -0.05f * r->angVel.x;
                if (j < gBodyTorque.x) {
                    gBodyTorque.x = j;
                }
            }
            if ((r->angVel.z < 0.0f) == (gBodyTorque.z < 0.0f)) {
                gBodyTorque.z *= 0.25f;
            } else {
                j = gCurRacerParams->rollDamping * -0.2f * r->angVel.z;
                tq = j;
                if (tq < 0.0f) {
                    tq = -tq;
                }
                if (gBodyTorque.z < 0.0f ? -gBodyTorque.z < tq : gBodyTorque.z < tq) {
                    gBodyTorque.z = j;
                }
            }
        }

        /* Boost push. */
        if (r->flags & 0x1000) {
            if (gRearContacts != 0) {
                b = r->throttle + 0.5f;
                if (b > 1.0f) {
                    b = 1.0f;
                }
                if (r->flags & 0x01000000) {
                    b *= 54.755554f;
                } else {
                    b *= 39.11111f;
                }
                c = RacerTopSpeed(r);
                if (c < r->forwardSpeed + b) {
                    b = c - r->forwardSpeed;
                    if (b < 0.0f) {
                        b = 0.0f;
                    }
                }
                sc = b * gTotalAxleForce;
                gRacerForce.x += sc * gCurRacerMtx->m[0][2];
                gRacerForce.y += sc * gCurRacerMtx->m[1][2];
                gRacerForce.z += sc * gCurRacerMtx->m[2][2];
            }
            r->flags &= 0xFEFFEFFF;
        }

        /* Integrate. */
        gAxleForce.x = gRacerForce.x * gCurRacerInvMtx->m[0][0] + gRacerForce.y * gCurRacerInvMtx->m[0][1] + gRacerForce.z * gCurRacerInvMtx->m[0][2];
        gAxleForce.y = gRacerForce.x * gCurRacerInvMtx->m[1][0] + gRacerForce.y * gCurRacerInvMtx->m[1][1] + gRacerForce.z * gCurRacerInvMtx->m[1][2];
        D_800881E8 *= gTotalLoadRecip;
        gAxleForce.z = gRacerForce.x * gCurRacerInvMtx->m[2][0] + gRacerForce.y * gCurRacerInvMtx->m[2][1] + gRacerForce.z * gCurRacerInvMtx->m[2][2];
        if ((gAxleForce.x < 0.0f) == (r->sideSpeed < 0.0f)) {
            if (r->sideSpeed < 0.0f) {
                c = -r->sideSpeed * 0.0036525426f;
            } else {
                c = r->sideSpeed * 0.0036525426f;
            }
            if (c > 1.0f) {
                c = 1.0f;
            } else if (c < 0.05f) {
                c = 0.0f;
            }
            c = 1.0f - c;
            c *= c * c;
            c = 1.0f - c;
            gAxleForce.x *= -c;
            gRacerForce.x = gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.y * gCurRacerMtx->m[0][1] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y = gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.y * gCurRacerMtx->m[1][1] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z = gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.y * gCurRacerMtx->m[2][1] + gAxleForce.z * gCurRacerMtx->m[2][2];
        }
        r->accel.x = gRacerForce.x * gTotalLoadRecip;
        r->accel.y = gRacerForce.y * gTotalLoadRecip;
        r->accel.z = gRacerForce.z * gTotalLoadRecip;
        r->vel.x += gPhysicsStep * r->accel.x;
        r->vel.y += gPhysicsStep * r->accel.y;
        r->vel.z += gPhysicsStep * r->accel.z;
        r->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        r->angAccel.y = gBodyTorque.y * gCurRacerParams->invInertiaY;
        r->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        r->angVel.x += gPhysicsStep * r->angAccel.x;
        r->angVel.y += gPhysicsStep * r->angAccel.y;
        r->angVel.z += gPhysicsStep * r->angAccel.z;
        if (r->angVel.y > 0.18f) {
            r->angVel.y = 0.18f;
        } else if (r->angVel.y < -0.18f) {
            r->angVel.y = -0.18f;
        }
        if (!(r->flags & 0x10)) {
            b = r->angVel.y;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 0.06f) {
                RacerStartSpinOut(r, 1);
            }
        }
        if (gWheelsDown != 0) {
            if (gFrontWheelsDown != 0 && gRearContacts != 0) {
                gLocalVel.x = r->vel.x * gCurRacerInvMtx->m[0][0] + r->vel.y * gCurRacerInvMtx->m[0][1] + r->vel.z * gCurRacerInvMtx->m[0][2];
                gLocalVel.y = r->vel.x * gCurRacerInvMtx->m[1][0] + r->vel.y * gCurRacerInvMtx->m[1][1] + r->vel.z * gCurRacerInvMtx->m[1][2];
                gLocalVel.z = r->vel.x * gCurRacerInvMtx->m[2][0] + r->vel.y * gCurRacerInvMtx->m[2][1] + r->vel.z * gCurRacerInvMtx->m[2][2];
                if (gLocalVel.y < 0.0f) {
                    j = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    j *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                } else {
                    j = gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
                }
                gLocalVel.y *= j;
                r->vel.x = gLocalVel.x * gCurRacerMtx->m[0][0] + gLocalVel.y * gCurRacerMtx->m[0][1] + gLocalVel.z * gCurRacerMtx->m[0][2];
                r->vel.y = gLocalVel.x * gCurRacerMtx->m[1][0] + gLocalVel.y * gCurRacerMtx->m[1][1] + gLocalVel.z * gCurRacerMtx->m[1][2];
                r->vel.z = gLocalVel.x * gCurRacerMtx->m[2][0] + gLocalVel.y * gCurRacerMtx->m[2][1] + gLocalVel.z * gCurRacerMtx->m[2][2];
            }
            if (r->angVel.x > 0.0f) {
                r->angVel.x *= gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                r->angVel.x *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
            } else {
                r->angVel.x *= gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                r->angVel.x *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
            }
            if ((r->angVel.z < 0.0f) == (r->angle[2] < 0.0f)
                || (r->angVel.z > 0.0f && (r->groundedWheels & 5))
                || (r->angVel.z < 0.0f && (r->groundedWheels & 0xA))) {
                r->angVel.z *= gCurRacerParams->frontBump * gCurRacerParams->rearBump;
                r->angVel.z *= gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
            }
        }

        /* Suspension. */
        b = r->angVel.x;
        c = r->angVel.z;
        gCurWheel = &r->wheel[0];
        q = r->vel.x * gCurRacerInvMtx->m[1][0] + r->vel.y * gCurRacerInvMtx->m[1][1] + r->vel.z * gCurRacerInvMtx->m[1][2];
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
        gPhysScratch = b * gCurRacerBody->frontZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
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

        gCurWheel = &r->wheel[1];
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
        gPhysScratch = b * gCurRacerBody->frontZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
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

        gCurWheel = &r->wheel[2];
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
        gPhysScratch = b * gCurRacerBody->rearZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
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

        gCurWheel = &r->wheel[3];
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
        gPhysScratch = b * gCurRacerBody->rearZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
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

        r->angle[0] += gPhysicsStep * r->angVel.x * 6.8356525e8f;
        r->angle[1] += gPhysicsStep * r->angVel.y * 6.8356525e8f;
        r->angle[2] += gPhysicsStep * r->angVel.z * 6.8356525e8f;
        RacerWrapAngles(r);
        UpdateOrientation(r);
        if (r->groundedWheels & 0xC) {
            b = gPathEdgeA[r->pathPoint].y + gPathEdgeB[r->pathPoint].y;
            b -= gPathEdgeA[r->prevPathPoint].y + gPathEdgeB[r->prevPathPoint].y;
            gSlopeEulerAngles[0] = AngleAtan2Lerp(b * 0.5f, gCurPath->height[r->pathPoint] - gCurPath->height[r->prevPathPoint]);
            gSlopeEulerAngles[1] = gCurRacerBody->angle[1];
            gSlopeEulerAngles[2] = 0;
            MtxEuler(gSlopeEulerAngles, gScratchMtx);
            e2 = r->speedBonus * r->speed * RacerRpmPerSpeed(r);
            gPathBoostVel.x = e2 * gScratchMtx->m[0][2];
            gPathBoostVel.y = e2 * gScratchMtx->m[1][2];
            gPathBoostSpeed = e2;
            gPathBoostVel.z = e2 * gScratchMtx->m[2][2];
        } else {
            gPathBoostVel.x = 0.0f;
            gPathBoostVel.y = 0.0f;
            gPathBoostVel.z = 0.0f;
            gPathBoostSpeed = 0.0f;
        }
        r->vel.x += gPathBoostVel.x;
        r->vel.y += gPathBoostVel.y;
        r->vel.z += gPathBoostVel.z;
        if (!(count & 1)) {
            res = RacerMoveCollide(r);
        } else {
            res = RacerMoveCollideGround(r);
        }
        if (res != 0) {
            UpdateOrientation(r);
        }
        r->vel.x -= gPathBoostVel.x;
        r->vel.y -= gPathBoostVel.y;
        r->vel.z -= gPathBoostVel.z;

        /* Spin-out tracking. */
        if (r->flags & 0x10) {
            gYawDelta = r->angle[1] - gYawDelta;
            if (gYawDelta < 0.0f && gYawDelta < -2.1474836e9f) {
                gYawDelta += 4294967296.0f;
            }
            if (gYawDelta > 0.0f && gYawDelta > 2.1474836e9f) {
                gYawDelta -= 4294967296.0f;
            }
            gYawDelta *= 8.381903e-8f;
            r->spinAngle += gYawDelta < 0.0f ? -gYawDelta : gYawDelta;
            if ((gFrameParity != 0) & (count == 1)) {
                gYawDelta = 360.0f - r->spinAngle;
                while (gYawDelta > 360.0f) {
                    gYawDelta -= 360.0f;
                }
                b = RacerTrackHeadingDiff(r);
                if ((r->angVel.y < 0.0f) != (b < 0.0f)) {
                    b = b < 0.0f ? b + 360.0f : 360.0f - b;
                } else {
                    b = b < 0.0f ? -b : b;
                }
                r->spinAngle += gYawDelta - b;
            }
            if (r->spinAngle > 270.0f) {
                r->angVel.y *= 0.99f;
            }
            if (r->angVel.y < 0.0f ? -r->angVel.y < 0.04f : r->angVel.y < 0.04f) {
                if (r->angVel.y < 0.0f) {
                    r->angVel.y = -0.04f;
                } else {
                    r->angVel.y = 0.04f;
                }
            }
            if (r->spinAngle > 382.5f) {
                r->spinAngle -= 360.0f;
            }
            if (r->spinAngle > 348.75f) {
                r->spinAngle = 0.0f;
                r->flags &= ~0x10;
                if (r->angVel.y > 0.048f) {
                    r->angVel.y = 0.048f;
                } else if (r->angVel.y < -0.048f) {
                    r->angVel.y = -0.048f;
                }
                if (r->flags & 2) {
                    RacerStartCrashTask(r);
                }
            }
        }
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + r->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + r->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + r->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + r->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + r->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + r->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        if (!(count & 1)) {
            if (r->flags & 0x02000000) {
                RacerUpdateWheelObj(r);
            }
            WheelFindGround(&r->wheel[0]);
        } else {
            WheelReprojectPlane(&r->wheel[0]);
        }
        r->prevGroundedWheels = r->groundedWheels;
        r->groundedWheels = 0;
        r->flags |= 0x10000;

        /* Ground contact. */
        gWheelSink0 = 0.0f;
        gWheelSink1 = 0.0f;
        gWheelSink2 = 0.0f;
        gWheel2Penetration = 0.0f;
        c = FloatRecipSafe(gCurRacerMtx->m[1][1]);
        gCurWheel = &r->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (r->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->frontSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->frontSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheelSink0 = -b;
                b = gWheelSink0 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            r->groundedWheels |= 1;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        j = gCurWheel->worldPos.y - q;
        if (j > 0.0f) {
            j *= c; tq = (r->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
            if (tq < j) {
                j = tq;
            }
            if (gCurRacerParams->frontSuspMax < gCurWheel->suspLen + j) {
                j = gCurRacerParams->frontSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += j;
            gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= j * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            j = gCurWheel->worldPos.y - q;
            if (j < 0.0f) {
                gWheelSink1 = -j;
                j = gWheelSink1 * 0.33f * c;
                if (gCurWheel->suspLen - j < gCurRacerParams->frontSuspMin) {
                    j = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= j;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink1 -= j * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            r->groundedWheels |= 2;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; i2 = (r->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
            if (i2 < b) {
                b = i2;
            }
            if (gCurRacerParams->rearSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->rearSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheelSink2 = -b;
                b = gWheelSink2 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink2 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            r->groundedWheels |= 4;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (r->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->rearSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->rearSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheel2Penetration = -b;
                b = gWheel2Penetration * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheel2Penetration -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            r->groundedWheels |= 8;
            gCurWheel->flags |= 0x80000000;
        }

        /* Wheels on loose ground (surface flag 2) slow the car on landing. */
        j = 0.0f;
        c = 0.0f;
        for (k = 0; k < 4; k++) {
            gCurWheel = &r->wheel[k];
            if (gSurfaceLooseFlags[gCurWheel->surface] & 2) {
                j += 1.0f;
                if (!(gCurWheel->flags & 0x80000000)) {
                    c += 1.0f;
                }
            }
        }
        if (r->groundedWheels != 0) {
            if (!(r->flags & 0x08000000)) {
                if (j - c > 0.0f) {
                    r->flags |= 0x08000000;
                    if (r->airTime >= 11) {
                        j *= 0.1f;
                    } else {
                        j = 0.2f;
                    }
                    if (r->nitroTimer != 0) {
                        j *= 0.5f;
                    }
                    j = 1.0f - ((1.0f - gCurRacerParams->tyreAdjust) * 0.5f + 0.5f) * j;
                    r->vel.x *= j;
                    r->vel.z *= j;
                }
            } else if (j < 1.0f) {
                r->flags &= 0xF7FFFFFF;
            }
        } else if (j < 1.0f || r->airTime >= 121) {
            r->flags &= 0xF7FFFFFF;
        }

        if (r->groundedWheels != 0) {
            if (r->prevGroundedWheels == 0 && (r->angVel.y > 0.06f || r->angVel.y < -0.06f)) {
                r->flags |= 0x10;
                r->grip[0] = 0.0f;
                r->grip[1] = 0.0f;
                r->vel.x *= 0.5f;
                r->vel.z *= 0.5f;
                r->wheel[0].flags |= 4;
                r->wheel[1].flags |= 4;
                r->wheel[2].flags |= 4;
                r->wheel[3].flags |= 4;
                SoundPlayAtRacer(gSpinOutSound, r, 0xFF);
            }
            if (r->airTime >= 11) {
                k = 0;
                if (r->vel.y < 0.0f) {
                    j = -r->vel.y * 0.09625668f;
                    k = j + RandSigned();
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                }
                n = 0;
                if (k >= 3) {
                    n = r->wheel[0].surface == 9;
                    n += r->wheel[1].surface == 9;
                    n += r->wheel[2].surface == 9;
                    n += r->wheel[3].surface == 9;
                }
                k2 = 0x3CF;
                if (n < 2) {
                    RacerRumblePulse(r, n);
                    k2 = gCrashImpactSounds[k];
                }
                SoundPlayAtRacer(k2, r, 0xFF);
                j = gAvgWheelNormal.y * 0.8f + (1.0f - gAvgWheelNormal.y);
                c = (1.0f - j) * r->vel.y;
                if (r->groundedWheels == 5) {
                    r->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[1].pos.x + gCurRacerBody->wheel[3].pos.x) * 0.5f);
                } else if (r->groundedWheels == 0xA) {
                    r->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[0].pos.x + gCurRacerBody->wheel[2].pos.x) * 0.5f);
                }
                c *= 0.25f;
                if (!(r->groundedWheels & 0xC)) {
                    r->angVel.x -= c * FloatRecipSafe(gCurRacerBody->frontZ);
                } else if (!(r->groundedWheels & 3)) {
                    r->angVel.x -= c * FloatRecipSafe(gCurRacerBody->rearZ);
                }
                r->vel.y *= j;
            } else {
                if (r->airTime >= 5 && (r->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], r, 0xFF);
                }
            }
            if ((r->groundedWheels == 5) | (r->groundedWheels == 0xA) || (r->groundedWheels == 3) | (r->groundedWheels == 0xC)) {
                r->twoWheelTime++;
            } else {
                if (r->airTime == 0 && r->twoWheelTime >= 5 && (r->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], r, 0xFF);
                }
                r->twoWheelTime = 0;
            }
            r->airTime = 0;
            gCurWheel = &r->wheel[0];
            gCurWheelPair = &r->wheel[1];
            gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
            gCurWheel = &r->wheel[2];
            gCurWheelPair = &r->wheel[3];
            gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
            gAvgWheelNormal.x *= 0.25f;
            gAvgWheelNormal.y *= 0.25f;
            gAvgWheelNormal.z *= 0.25f;
            k = 0;
            if (gWheelSink0 > 0.0f) {
                k = 1;
            }
            if (gWheelSink1 > 0.0f) {
                k |= 2;
            }
            if (gWheelSink2 > 0.0f) {
                k |= 4;
            }
            if (gWheel2Penetration > 0.0f) {
                k |= 8;
            }
            j = 0.0f;
            c = 0.0f;
            switch (k) {
            case 6:
            case 7:
            case 9:
            case 11:
            case 13:
            case 14:
            case 15:
                q = (gWheelSink0 + gWheelSink1 + gWheelSink2 + gWheel2Penetration) * 0.25f;
                r->pos.x += q * gAvgWheelNormal.x;
                r->pos.y += q * gAvgWheelNormal.y;
                r->pos.z += q * gAvgWheelNormal.z;
                gWheelSink0 -= q;
                gWheelSink1 -= q;
                gWheelSink2 -= q;
                gWheel2Penetration -= q;
                j = ((gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) + (gWheel2Penetration + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ)) * 0.5f;
                c = ((gWheelSink1 - gWheelSink0) * FloatRecipSafe(r->wheel[0].localX) + (gWheel2Penetration - gWheelSink2) * FloatRecipSafe(r->wheel[2].localX)) * 0.5f;
                break;
            case 3:
                q = (gWheelSink1 + gWheelSink0) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[0];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gCurWheel = &r->wheel[1];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink1 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->rearZ);
                r->pos.x -= q * gAvgWheelNormal.x;
                r->pos.y -= q * gAvgWheelNormal.y;
                r->pos.z -= q * gAvgWheelNormal.z;
                j = (gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) * 0.5f;
                c = (gWheelSink1 - gWheelSink0) * FloatRecipSafe(r->wheel[0].localX);
                break;
            case 12:
                q = (gWheel2Penetration + gWheelSink2) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[2];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gCurWheel = &r->wheel[3];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheel2Penetration -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->frontZ);
                r->pos.x += q * gAvgWheelNormal.x;
                r->pos.y += q * gAvgWheelNormal.y;
                r->pos.z += q * gAvgWheelNormal.z;
                j = (gWheel2Penetration + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ) * 0.5f;
                c = (gWheel2Penetration - gWheelSink2) * FloatRecipSafe(r->wheel[2].localX);
                break;
            case 5:
                q = (gWheelSink0 + gWheelSink2) * 0.5f * FloatRecipSafe(r->wheel[3].localX);
                r->pos.x -= q * gAvgWheelNormal.x;
                r->pos.y -= q * gAvgWheelNormal.y;
                r->pos.z -= q * gAvgWheelNormal.z;
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink0 * FloatRecipSafe(r->wheel[0].localX) + gWheelSink2 * FloatRecipSafe(r->wheel[2].localX)) * 0.5f;
                break;
            case 10:
                q = (gWheelSink1 + gWheel2Penetration) * 0.5f * FloatRecipSafe(r->wheel[2].localX);
                r->pos.x += q * gAvgWheelNormal.x;
                r->pos.y += q * gAvgWheelNormal.y;
                r->pos.z += q * gAvgWheelNormal.z;
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheel2Penetration * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink1 * FloatRecipSafe(r->wheel[1].localX) + gWheel2Penetration * FloatRecipSafe(r->wheel[3].localX)) * 0.5f;
                break;
            case 1:
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink0 * FloatRecipSafe(r->wheel[0].localX);
                break;
            case 2:
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink1 * FloatRecipSafe(r->wheel[1].localX);
                break;
            case 4:
                j = gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink2 * FloatRecipSafe(r->wheel[2].localX);
                break;
            case 8:
                j = gWheel2Penetration * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheel2Penetration * FloatRecipSafe(r->wheel[3].localX);
                break;
            }
            j *= 2.2557654e8f;
            c *= 2.2557654e8f;
            if (j > 5.368709e8f) {
                j *= 0.5f;
            }
            r->angle[0] += j;
            r->angle[2] += c;
            if (((q != 0.0f) | (j != 0.0f)) || c != 0.0f) {
                gCurRacerBody->angle[0] = MathAngleFromFloat(&r->angle[0]);
                gCurRacerBody->angle[1] = MathAngleFromFloat(&r->angle[1]);
                gCurRacerBody->angle[2] = MathAngleFromFloat(&r->angle[2]);
                MtxEulerTransAndInv(gCurRacerBody->angle, &r->pos.x, gCurRacerMtx, gCurRacerInvMtx);
                gRacerMtxPtrs[r->index] = gCurRacerMtx;
                gRacerInvMtxPtrs[r->index] = gCurRacerInvMtx;
                gCurWheel = &r->wheel[0];
                gCurWheelPair = &r->wheel[1];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + r->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + r->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + r->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                gCurWheel = &r->wheel[2];
                gCurWheelPair = &r->wheel[3];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + r->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + r->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + r->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
            }
        } else {
            r->twoWheelTime = 0;
            r->airTime++;
            r->flags |= 0x20000;
        }

        /* Speeds in the car frame. */
        r->forwardSpeed = r->vel.x * gCurRacerInvMtx->m[2][0] + r->vel.y * gCurRacerInvMtx->m[2][1] + r->vel.z * gCurRacerInvMtx->m[2][2];
        r->sideSpeed = r->vel.x * gCurRacerInvMtx->m[0][0] + r->vel.y * gCurRacerInvMtx->m[0][1] + r->vel.z * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(r->heading - gCurRacerBody->angle[1], &gPhysCos);
        lat = r->sideSpeed * gPhysSin + r->forwardSpeed * gPhysCos;
        if (lat < 0.0f) {
            lat = -lat;
        }
        r->speed = lat;
        if (r->groundedWheels != 0) {
            r->wheelSpeed = lat + gPathBoostSpeed;
        } else if (r->gear != 0) {
            r->wheelSpeed = r->rpm * FloatRecipSafe(gCurRacerParams->gearRatio[r->gear - 1] * r->driveRatio) * 0.0017453294f * r->wheel[2].radius + r->speedBonus;
        }
        if (r->speed > 0.7822222f) {
            if (gPhysSin < 0.0f) {
                gUphillFactor -= gPhysSin;
            } else {
                gUphillFactor += gPhysSin;
            }
        }
        if (gUphillFactor > 1.0f) {
            gUphillFactor = 1.0f;
        }
        r->uphill = r->uphill * 0.67f + gUphillFactor * 0.33f;
        b = r->accel.x * gCurRacerInvMtx->m[2][0] + r->accel.y * gCurRacerInvMtx->m[2][1] + r->accel.z * gCurRacerInvMtx->m[2][2];
        b += D_800881E8;
        r->longAccel = r->longAccel * 0.65f + b * 0.35f;
        c = r->forwardSpeed;
        if (c < 1.0f) {
            if (c > -1.0f) {
                c = 0.0f;
            }
        }
        gCurWheel = &r->wheel[0];
        j = c * FloatRecipSafe(r->wheel[0].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &r->wheel[1];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &r->wheel[2];
        j = c * FloatRecipSafe(r->wheel[2].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &r->wheel[3];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
    }

    /* Skid marks and dust. */
    RacerSyncBody(r, gCurRacerBody);
    if (gCurRacerBody->flags & gObjFlagActive) {
        if (r->nitroTimer != 0 && r->gear > 0 && r->forwardSpeed > 20.0f) {
            ParticleSpawnRandom(r, 2);
            ParticleSpawnRandom(r, 3);
            return;
        }
        fr6 = 0;
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        count = r->flags & 0x30;
        k = r->wheel[0].flags | r->wheel[1].flags;
        count |= k & 4;
        if ((k & 0x20) && r->grip[0] < 0.25f) {
            fr6 = 1;
        }
        count |= fr6;
        if (r->flags & 2) {
            count |= gPrevFrontContacts == 0 && gFrontWheelsDown != 0;
            if (count != 0) {
                ParticleSpawnSurface(r, 0);
                ParticleSpawnSurface(r, 1);
            } else if (r->speed > 1.5644444f) {
                if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                    ParticleSpawnSurface(r, 0);
                }
                if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                    ParticleSpawnSurface(r, 1);
                }
            }
        }
        fr7 = 0;
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        k = r->wheel[2].flags | r->wheel[3].flags;
        count |= r->nitroTimer >= 91;
        count |= k & 0x10;
        count |= k & 4;
        if ((k & 0x20) && r->grip[1] < 0.25f) {
            fr7 = 1;
        }
        count |= fr7;
        count |= gRearWheelsDownPrev == 0 && gRearContacts != 0;
        if (count != 0) {
            ParticleSpawnSurface(r, 2);
            ParticleSpawnSurface(r, 3);
        } else if (r->speed > 1.5644444f) {
            if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                ParticleSpawnSurface(r, 2);
            }
            if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                ParticleSpawnSurface(r, 3);
            }
        }
    }
}
