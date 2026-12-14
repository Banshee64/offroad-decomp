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
 * - RacerStartSpinOut(racer, 1) and RacerWrapAngles(racer) take the racer only (m2c's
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
 *   loop counter, switch flags); racer now gets s1 as in retail.
 * - Loop head: `t = racer->steer * 0.8f * steerRange` after the angle copy, stored to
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
 * surface==9 count, `count = racer->flags & 0x30` before the wheel flags,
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
 * - Left: racer/k swap (retail k=s0, racer=s1; racer's global-alloc priority wins here),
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
 * - Front block: the steer-dot j is q; b = racer->forwardSpeed for gLocalVel is w;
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
#include "offroad_track.h"

typedef signed char s8;




extern s32 RacerMoveCollide(Racer *);
extern s32 RacerMoveCollideTrack(Racer *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerWrapAngles(Racer *);
extern void RacerSyncBody(Racer *, RacerBody *);
extern void RacerStartNitro(Racer *);
extern float RacerTopSpeed(Racer *);
extern float RacerRpmPerSpeed(Racer *);
extern float RacerTrackHeadingDiff(Racer *);
extern void RacerRestoreCameraMode(Racer *);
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
extern void RacerRumblePulse(Racer *);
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
extern float gWheelSink3;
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
extern TrackPath *gCurPath;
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

/* Player racer physics: gPhysicsSubsteps sub-steps of engine, steering, axle
   loads, tyre friction, suspension, integration and ground contact. */
void RacerPhysicsDrive(Racer *racer)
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

    boost = racer->boost;
    if (racer->shiftBoostTimer > 0) {
        boost += racer->shiftBoostTimer * 0.02f;
        racer->shiftBoostTimer--;
    }
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    if (racer->flags & 0x10000000) {
        RacerStartNitro(racer);
    }
    for (count = gPhysicsSubsteps; count > 0; count--) {
        gYawDelta = racer->angle[1];
        tq = racer->steer * 0.8f * gCurRacerParams->steerRange;
        gPrevFrontContacts = gBitCount2[racer->prevGroundedWheels & 3];
        gRearWheelsDownPrev = gBitCount2[(racer->prevGroundedWheels >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[racer->groundedWheels & 3];
        gRearContacts = gBitCount2[(racer->groundedWheels >> 2) & 3];
        racer->steerAngle = tq;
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
        if (racer->brake >= 0.05f) {
            b = racer->brake * racer->brake;
            b *= racer->brake;
            gFrontBrakeTorque = b * 5500.0f;
            gRearBrakeTorque = gFrontBrakeTorque;
        } else {
            gFrontBrakeTorque = 0.0f;
            gRearBrakeTorque = 0.0f;
        }
        gCurWheel = &racer->wheel[2];
        if (racer->gear > 0) {
            gRpmWork = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else if (racer->gear == -1) {
            gRpmWork = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[0] * -1.5f * racer->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else {
            gRpmWork = racer->throttle * 8000.0f;
        }
        b = racer->throttle * 8000.0f;
        racer->wheelRpm = racer->wheelRpm * 0.75f + gRpmWork * 0.25f;
        gRpmWork = racer->wheelRpm;
        c = b - gRpmWork;
        if (racer->gear == 1) {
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
        if (racer->gear > 0) {
            if ((racer->groundedWheels & 0xC) && (b = gRpmWork - b) > 0.0f) {
                gDriveTorque = 0.0f;
                c = gRpmBrakeCurve[k] * (1.0f - c) + gRpmBrakeCurve[k + 1] * c;
                c *= gCurRacerParams->gearRatio[racer->gear - 1];
                if (gRpmBrakeCurve[k + 1] == 0.0f) {
                    racer->flags &= ~0x400;
                }
                if (racer->flags & 0x400) {
                    c *= 100.0f;
                } else {
                    c *= 10.0f;
                }
                if (b < 1000.0f) {
                    b *= 0.001f;
                    racer->flags &= ~0x400;
                    c *= b;
                }
                gRearBrakeTorque += c;
            } else {
                tq = gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c;
                racer->flags &= ~0x400;
                gEngineTorque = gCurRacerParams->engineTorque * tq;
                if (racer->throttle < 0.05f) {
                    gEngineTorque *= 0.0f;
                }
                b = gGearTorqueScale[racer->gear] * gCurRacerParams->gearRatio[racer->gear - 1];
                gDriveTorque = racer->torqueScale * gEngineTorque * b;
                if (racer->flags & 0x400000) {
                    gDriveTorque *= 1.33f;
                }
                if (racer->flags & 0x2000) {
                    gRpmWork = 750.0f;
                    racer->rpm -= 1000.0f;
                }
                if (racer->shiftBoostTimer != 0) {
                    racer->rpm += racer->shiftBoostTimer * 30;
                }
            }
        } else if (racer->gear == -1) {
            gEngineTorque = gCurRacerParams->engineTorque * (gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c);
            if (racer->throttle < 0.05f) {
                gEngineTorque = 0.0f;
            }
            gDriveTorque = racer->torqueScale * -1.5f * gCurRacerParams->gearRatio[0] * gEngineTorque;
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
                gRpmWork = racer->throttle * 8000.0f;
            }
            gRpmWork = (gRpmWork - racer->rpm) * 0.125f;
        }
        racer->rpm += gRpmWork;
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }
        if (racer->flags & 0x10) {
            gDriveTorque = 0.0f;
        }
        gFwdDragForce = racer->forwardSpeed * 0.00175f * racer->forwardSpeed;
        if (racer->forwardSpeed < 0.0f) {
            gFwdDragForce = -gFwdDragForce;
        }
        if (racer->groundedWheels == 0) {
            gFwdDragForce *= 0.5f;
        }
        gFwdDragForce *= gCurRacerParams->dragScale;
        gSideDragForce = racer->sideSpeed * 0.00175f * racer->sideSpeed;
        if (racer->sideSpeed < 0.0f) {
            gSideDragForce = -gSideDragForce;
        }
        gSteerRadians = racer->steerAngle * 1.4629181e-9f;
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && gSteerRadians != 0.0f) {
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gTurnRadius = FloatRecipSafe(gTurnCurvature);
            b = racer->forwardSpeed;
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
        if (gLateralAccel > racer->latAccel) {
            racer->latAccel = racer->latAccel * 0.9f + gLateralAccel * 0.1f;
        } else {
            racer->latAccel = racer->latAccel * 0.4f + gLateralAccel * 0.6f;
        }

        /* Steering load split. */
        if (__builtin_abs(gCurRacerBody->angle[0]) <= 0x3FFFFFFF) {
            j = gCurRacerBody->chassisAngle[0] * 0.75f;
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
            j = racer->longAccel;
            if (j > 0.55f) {
                j = 0.55f;
            } else if (j < -0.77f) {
                j = -0.77f;
            }
            c = racer->speed * 0.0036525426f;
            if (c > 1.0f) {
                c = 1.0f;
            }
            c = (racer->gripScale - 0.9f) * (c * 0.8f + 0.2f) + 1.0f;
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
            b = racer->latAccel * racer->gripScale * gCurRacerParams->cgHeight * gPhysCos * gFrontAxleForce * gCurRacerParams->frontGrip;
            gFrontWheelLoad0 = gFrontAxleLoad * (o + c) - b;
            gFrontWheelLoad1 = gFrontAxleLoad * (o - c) + b;
            c = gCurRacerParams->cgHeight * gCurRacerParams->rearGrip * gPhysSin;
            b = racer->latAccel * racer->gripScale * gCurRacerParams->cgHeight * gPhysCos * gRearAxleForce * gCurRacerParams->rearGrip;
            gRearWheelLoad0 = gRearAxleLoad * (o + c) - b;
            gRearWheelLoad1 = gRearAxleLoad * (o - c) + b;
        } else {
            gFrontWheelLoad0 = gFrontWheelLoad1 = gFrontAxleBaseLoad * 0.5f;
            gRearWheelLoad0 = gRearWheelLoad1 = gRearAxleBaseLoad * 0.5f;
        }

        /* Mean ground normal under the four wheels. */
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
        b = racer->longAccel * 0.455f;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -0.9f) {
            b = -0.9f;
        }
        c = racer->forwardSpeed * 0.0036525426f;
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
        gWheelLoad0 = racer->wheelLoad[0] * 0.75f + gWheelLoad0 * 0.25f;
        gWheelLoad1 = racer->wheelLoad[1] * 0.75f + gWheelLoad1 * 0.25f;
        gWheelLoad2 = racer->wheelLoad[2] * 0.75f + gWheelLoad2 * 0.25f;
        gWheel3Load = racer->wheelLoad[3] * 0.75f + gWheel3Load * 0.25f;
        racer->wheelLoad[0] = gWheelLoad0;
        racer->wheelLoad[1] = gWheelLoad1;
        racer->wheelLoad[2] = gWheelLoad2;
        racer->wheelLoad[3] = gWheel3Load;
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
        j = racer->grip[0] * racer->grip[0];
        gLateralAccel *= j * 0.75f + 0.25f;
        gCorneringForce.x = gLateralAccel * gPhysCos;
        gCorneringForce.y = 0.0f;
        gCorneringForce.z = -gLateralAccel * gPhysSin;
        gRacerForce.x = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[0][0];
        gRacerForce.y = 0.0f;
        gRacerForce.z = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[2][0];
        gRacerForce.x -= gSideDragForce * gCurRacerMtx->m[0][0] + gFwdDragForce * gCurRacerMtx->m[0][2];
        gRacerForce.z -= gSideDragForce * gCurRacerMtx->m[2][0] + gFwdDragForce * gCurRacerMtx->m[2][2];
        if (racer->vel.y < 0.0f) {
            if (racer->airTime >= 5) {
                if (racer->vel.y < -273.77777f) {
                    racer->vel.y = -273.77777f;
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
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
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
            gPhysSin = AngleSinCosLerp(racer->steerAngle, &gPhysCos);
            rx = racer->sideSpeed + racer->angVel.y * gCurRacerParams->frontAxleZ;
            w = racer->forwardSpeed;
            gLocalVel.x = rx * gPhysCos - w * gPhysSin;
            gLocalVel.z = rx * gPhysSin + w * gPhysCos;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gPhysScratch = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gFrontAxleForce;
            }
            q = racer->vel.x * gRacerGroundNormal.x + racer->vel.y * gRacerGroundNormal.y + racer->vel.z * gRacerGroundNormal.z;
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
            if (racer->grip[0] < 0.95f) {
                gAxleGrip = racer->grip[0] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            rx = racer->grip[0] * gLocalVel.x * gFrontAxleForce;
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
                if (racer->grip[0] >= 0.95f) {
                    racer->grip[0] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b);
                    if (racer->grip[0] > 1.0f) {
                        racer->grip[0] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && racer->grip[0] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && racer->grip[0] < 0.65f)) {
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
                if (racer->grip[0] < c) {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b) * c;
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
            if (racer->grip[0] >= 0.95f) {
                racer->grip[0] = 1.0f;
            } else {
                racer->grip[0] = racer->grip[0] * 0.98f + (1.0f - 0.98f);
                if (racer->grip[0] > 1.0f) {
                    racer->grip[0] = 1.0f;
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
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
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
            gLocalVel.x = racer->sideSpeed + racer->angVel.y * gCurRacerParams->rearAxleZ;
            gLocalVel.z = racer->forwardSpeed;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gAxleRollDrag *= spd;
            gPhysScratch = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            q = racer->vel.x * gRacerGroundNormal.x + racer->vel.y * gRacerGroundNormal.y + racer->vel.z * gRacerGroundNormal.z;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            if (racer->grip[1] < 0.95f) {
                gAxleGrip = racer->grip[1] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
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
            rx = racer->grip[1] * gLocalVel.x * gRearAxleForce;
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
            if (racer->flags & 0x800000) {
                b *= 0.67f;
            } else if (racer->flags & 0x400000) {
                b *= 2.5f;
            }
            c = b * b;
            if (rx + w < c) {
                if (racer->grip[1] >= 0.95f) {
                    racer->grip[1] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[1] = b * racer->grip[1] + (1.0f - b);
                    if (racer->grip[1] > 1.0f) {
                        racer->grip[1] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && racer->grip[1] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && racer->grip[1] < 0.65f)) {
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
                if (racer->grip[1] < c) {
                    j = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[1] = j * racer->grip[1] + (1.0f - j) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    racer->grip[1] = b * racer->grip[1] + (1.0f - b) * c;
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
                if (racer->gear > 0) {
                    c = 572.95776f;
                    c *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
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
            if (racer->grip[1] >= 0.95f) {
                racer->grip[1] = 1.0f;
            } else {
                racer->grip[1] = racer->grip[1] * 0.98f + (1.0f - 0.98f);
                if (racer->grip[1] > 1.0f) {
                    racer->grip[1] = 1.0f;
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
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && !(racer->flags & 0x10)) {
            gGripSum *= 0.5f;
            racer->angVel.y *= 1.0f - gGripSum * 0.08f;
            b = racer->grip[0] - racer->grip[1];
            if (b > 0.0f) {
                b *= racer->steer * 0.005f;
                if (racer->forwardSpeed > 0.0f) {
                    racer->angVel.y += b;
                } else {
                    racer->angVel.y -= b;
                }
                if (racer->angVel.y > 0.18f) {
                    racer->angVel.y = 0.18f;
                }
                if (racer->angVel.y < -0.18f) {
                    racer->angVel.y = -0.18f;
                }
            }
            j = racer->grip[0] * racer->grip[0];
            gSteerRadians *= j * 0.75f + 0.25f;
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gSteerRadians = -gPhysicsStep * racer->forwardSpeed * gTurnCurvature * 6.8356525e8f;
            racer->angle[1] += gSteerRadians;
        }
        if (gWheelsDown != 0) {
            if ((racer->flags & 2) && gFrontWheelsDown != 0) {
                gPhysSin = AngleSinCosLerp(racer->steerAngle, &gPhysCos);
                gRacerGroundNormal.x = gCurRacerMtx->m[0][0] * gPhysCos - gCurRacerMtx->m[0][2] * gPhysSin;
                gRacerGroundNormal.y = gCurRacerMtx->m[1][0] * gPhysCos - gCurRacerMtx->m[1][2] * gPhysSin;
                gRacerGroundNormal.z = gCurRacerMtx->m[2][0] * gPhysCos - gCurRacerMtx->m[2][2] * gPhysSin;
                if (racer->groundedWheels & 1) {
                    gCurWheel = &racer->wheel[0];
                    j = gCurWheel->normal.x * gRacerGroundNormal.x + gCurWheel->normal.y * gRacerGroundNormal.y + gCurWheel->normal.z * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    gFrontScrubSum += j * 1.4142271f;
                }
                if (racer->groundedWheels & 2) {
                    gCurWheel = &racer->wheel[1];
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
                    if (!(racer->groundedWheels & 5) && gBodyTorque.z <= 0.0f) {
                        gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                    }
                } else if (j < 0.0f && !(racer->groundedWheels & 0xA) && gBodyTorque.z >= 0.0f) {
                    gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                }
                if (c > 0.0f) {
                    if (!(racer->groundedWheels & 3) && gBodyTorque.x >= 0.0f) {
                        gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                    }
                } else if (c < 0.0f && !(racer->groundedWheels & 0xC) && gBodyTorque.x <= 0.0f) {
                    gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                }
            }
        } else {
            if ((racer->angVel.x < 0.0f) == (gBodyTorque.x < 0.0f)) {
                gBodyTorque.x *= 0.5f;
            } else if (racer->angVel.x > 0.0f) {
                j = gCurRacerParams->pitchDamping * -0.05f * racer->angVel.x;
                if (j < gBodyTorque.x) {
                    gBodyTorque.x = j;
                }
            }
            if ((racer->angVel.z < 0.0f) == (gBodyTorque.z < 0.0f)) {
                gBodyTorque.z *= 0.25f;
            } else {
                j = gCurRacerParams->rollDamping * -0.2f * racer->angVel.z;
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
        if (racer->flags & 0x1000) {
            if (gRearContacts != 0) {
                b = racer->throttle + 0.5f;
                if (b > 1.0f) {
                    b = 1.0f;
                }
                if (racer->flags & 0x01000000) {
                    b *= 54.755554f;
                } else {
                    b *= 39.11111f;
                }
                c = RacerTopSpeed(racer);
                if (c < racer->forwardSpeed + b) {
                    b = c - racer->forwardSpeed;
                    if (b < 0.0f) {
                        b = 0.0f;
                    }
                }
                sc = b * gTotalAxleForce;
                gRacerForce.x += sc * gCurRacerMtx->m[0][2];
                gRacerForce.y += sc * gCurRacerMtx->m[1][2];
                gRacerForce.z += sc * gCurRacerMtx->m[2][2];
            }
            racer->flags &= 0xFEFFEFFF;
        }

        /* Integrate. */
        gAxleForce.x = gRacerForce.x * gCurRacerInvMtx->m[0][0] + gRacerForce.y * gCurRacerInvMtx->m[0][1] + gRacerForce.z * gCurRacerInvMtx->m[0][2];
        gAxleForce.y = gRacerForce.x * gCurRacerInvMtx->m[1][0] + gRacerForce.y * gCurRacerInvMtx->m[1][1] + gRacerForce.z * gCurRacerInvMtx->m[1][2];
        D_800881E8 *= gTotalLoadRecip;
        gAxleForce.z = gRacerForce.x * gCurRacerInvMtx->m[2][0] + gRacerForce.y * gCurRacerInvMtx->m[2][1] + gRacerForce.z * gCurRacerInvMtx->m[2][2];
        if ((gAxleForce.x < 0.0f) == (racer->sideSpeed < 0.0f)) {
            if (racer->sideSpeed < 0.0f) {
                c = -racer->sideSpeed * 0.0036525426f;
            } else {
                c = racer->sideSpeed * 0.0036525426f;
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
        racer->accel.x = gRacerForce.x * gTotalLoadRecip;
        racer->accel.y = gRacerForce.y * gTotalLoadRecip;
        racer->accel.z = gRacerForce.z * gTotalLoadRecip;
        racer->vel.x += gPhysicsStep * racer->accel.x;
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->vel.z += gPhysicsStep * racer->accel.z;
        racer->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        racer->angAccel.y = gBodyTorque.y * gCurRacerParams->invInertiaY;
        racer->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        racer->angVel.x += gPhysicsStep * racer->angAccel.x;
        racer->angVel.y += gPhysicsStep * racer->angAccel.y;
        racer->angVel.z += gPhysicsStep * racer->angAccel.z;
        if (racer->angVel.y > 0.18f) {
            racer->angVel.y = 0.18f;
        } else if (racer->angVel.y < -0.18f) {
            racer->angVel.y = -0.18f;
        }
        if (!(racer->flags & 0x10)) {
            b = racer->angVel.y;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 0.06f) {
                RacerStartSpinOut(racer, 1);
            }
        }
        if (gWheelsDown != 0) {
            if (gFrontWheelsDown != 0 && gRearContacts != 0) {
                gLocalVel.x = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
                gLocalVel.y = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];
                gLocalVel.z = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
                if (gLocalVel.y < 0.0f) {
                    j = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    j *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                } else {
                    j = gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
                }
                gLocalVel.y *= j;
                racer->vel.x = gLocalVel.x * gCurRacerMtx->m[0][0] + gLocalVel.y * gCurRacerMtx->m[0][1] + gLocalVel.z * gCurRacerMtx->m[0][2];
                racer->vel.y = gLocalVel.x * gCurRacerMtx->m[1][0] + gLocalVel.y * gCurRacerMtx->m[1][1] + gLocalVel.z * gCurRacerMtx->m[1][2];
                racer->vel.z = gLocalVel.x * gCurRacerMtx->m[2][0] + gLocalVel.y * gCurRacerMtx->m[2][1] + gLocalVel.z * gCurRacerMtx->m[2][2];
            }
            if (racer->angVel.x > 0.0f) {
                racer->angVel.x *= gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                racer->angVel.x *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
            } else {
                racer->angVel.x *= gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                racer->angVel.x *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
            }
            if ((racer->angVel.z < 0.0f) == (racer->angle[2] < 0.0f)
                || (racer->angVel.z > 0.0f && (racer->groundedWheels & 5))
                || (racer->angVel.z < 0.0f && (racer->groundedWheels & 0xA))) {
                racer->angVel.z *= gCurRacerParams->frontBump * gCurRacerParams->rearBump;
                racer->angVel.z *= gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
            }
        }

        /* Suspension. */
        b = racer->angVel.x;
        c = racer->angVel.z;
        gCurWheel = &racer->wheel[0];
        q = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];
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

        racer->angle[0] += gPhysicsStep * racer->angVel.x * 6.8356525e8f;
        racer->angle[1] += gPhysicsStep * racer->angVel.y * 6.8356525e8f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 6.8356525e8f;
        RacerWrapAngles(racer);
        UpdateOrientation(racer);
        if (racer->groundedWheels & 0xC) {
            b = gPathEdgeA[racer->pathPoint].y + gPathEdgeB[racer->pathPoint].y;
            b -= gPathEdgeA[racer->prevPathPoint].y + gPathEdgeB[racer->prevPathPoint].y;
            gSlopeEulerAngles[0] = AngleAtan2Lerp(b * 0.5f, gCurPath->dist[racer->pathPoint] - gCurPath->dist[racer->prevPathPoint]);
            gSlopeEulerAngles[1] = gCurRacerBody->angle[1];
            gSlopeEulerAngles[2] = 0;
            MtxEuler(gSlopeEulerAngles, gScratchMtx);
            e2 = racer->speedBonus * racer->speed * RacerRpmPerSpeed(racer);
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
        racer->vel.x += gPathBoostVel.x;
        racer->vel.y += gPathBoostVel.y;
        racer->vel.z += gPathBoostVel.z;
        if (!(count & 1)) {
            res = RacerMoveCollide(racer);
        } else {
            res = RacerMoveCollideTrack(racer);
        }
        if (res != 0) {
            UpdateOrientation(racer);
        }
        racer->vel.x -= gPathBoostVel.x;
        racer->vel.y -= gPathBoostVel.y;
        racer->vel.z -= gPathBoostVel.z;

        /* Spin-out tracking. */
        if (racer->flags & 0x10) {
            gYawDelta = racer->angle[1] - gYawDelta;
            if (gYawDelta < 0.0f && gYawDelta < -2.1474836e9f) {
                gYawDelta += 4294967296.0f;
            }
            if (gYawDelta > 0.0f && gYawDelta > 2.1474836e9f) {
                gYawDelta -= 4294967296.0f;
            }
            gYawDelta *= 8.381903e-8f;
            racer->spinAngle += gYawDelta < 0.0f ? -gYawDelta : gYawDelta;
            if ((gFrameParity != 0) & (count == 1)) {
                gYawDelta = 360.0f - racer->spinAngle;
                while (gYawDelta > 360.0f) {
                    gYawDelta -= 360.0f;
                }
                b = RacerTrackHeadingDiff(racer);
                if ((racer->angVel.y < 0.0f) != (b < 0.0f)) {
                    b = b < 0.0f ? b + 360.0f : 360.0f - b;
                } else {
                    b = b < 0.0f ? -b : b;
                }
                racer->spinAngle += gYawDelta - b;
            }
            if (racer->spinAngle > 270.0f) {
                racer->angVel.y *= 0.99f;
            }
            if (racer->angVel.y < 0.0f ? -racer->angVel.y < 0.04f : racer->angVel.y < 0.04f) {
                if (racer->angVel.y < 0.0f) {
                    racer->angVel.y = -0.04f;
                } else {
                    racer->angVel.y = 0.04f;
                }
            }
            if (racer->spinAngle > 382.5f) {
                racer->spinAngle -= 360.0f;
            }
            if (racer->spinAngle > 348.75f) {
                racer->spinAngle = 0.0f;
                racer->flags &= ~0x10;
                if (racer->angVel.y > 0.048f) {
                    racer->angVel.y = 0.048f;
                } else if (racer->angVel.y < -0.048f) {
                    racer->angVel.y = -0.048f;
                }
                if (racer->flags & 2) {
                    RacerRestoreCameraMode(racer);
                }
            }
        }
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        if (!(count & 1)) {
            if (racer->flags & 0x02000000) {
                RacerUpdateWheelObj(racer);
            }
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane(&racer->wheel[0]);
        }
        racer->prevGroundedWheels = racer->groundedWheels;
        racer->groundedWheels = 0;
        racer->flags |= 0x10000;

        /* Ground contact. */
        gWheelSink0 = 0.0f;
        gWheelSink1 = 0.0f;
        gWheelSink2 = 0.0f;
        gWheelSink3 = 0.0f;
        c = FloatRecipSafe(gCurRacerMtx->m[1][1]);
        gCurWheel = &racer->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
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
            racer->groundedWheels |= 1;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        j = gCurWheel->worldPos.y - q;
        if (j > 0.0f) {
            j *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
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
            racer->groundedWheels |= 2;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; i2 = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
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
            racer->groundedWheels |= 4;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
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
                gWheelSink3 = -b;
                b = gWheelSink3 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink3 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            racer->groundedWheels |= 8;
            gCurWheel->flags |= 0x80000000;
        }

        /* Wheels on loose ground (surface flag 2) slow the car on landing. */
        j = 0.0f;
        c = 0.0f;
        for (k = 0; k < 4; k++) {
            gCurWheel = &racer->wheel[k];
            if (gSurfaceLooseFlags[gCurWheel->surface] & 2) {
                j += 1.0f;
                if (!(gCurWheel->flags & 0x80000000)) {
                    c += 1.0f;
                }
            }
        }
        if (racer->groundedWheels != 0) {
            if (!(racer->flags & 0x08000000)) {
                if (j - c > 0.0f) {
                    racer->flags |= 0x08000000;
                    if (racer->airTime >= 11) {
                        j *= 0.1f;
                    } else {
                        j = 0.2f;
                    }
                    if (racer->nitroTimer != 0) {
                        j *= 0.5f;
                    }
                    j = 1.0f - ((1.0f - gCurRacerParams->tyreAdjust) * 0.5f + 0.5f) * j;
                    racer->vel.x *= j;
                    racer->vel.z *= j;
                }
            } else if (j < 1.0f) {
                racer->flags &= 0xF7FFFFFF;
            }
        } else if (j < 1.0f || racer->airTime >= 121) {
            racer->flags &= 0xF7FFFFFF;
        }

        if (racer->groundedWheels != 0) {
            if (racer->prevGroundedWheels == 0 && (racer->angVel.y > 0.06f || racer->angVel.y < -0.06f)) {
                racer->flags |= 0x10;
                racer->grip[0] = 0.0f;
                racer->grip[1] = 0.0f;
                racer->vel.x *= 0.5f;
                racer->vel.z *= 0.5f;
                racer->wheel[0].flags |= 4;
                racer->wheel[1].flags |= 4;
                racer->wheel[2].flags |= 4;
                racer->wheel[3].flags |= 4;
                SoundPlayAtRacer(gSpinOutSound, racer, 0xFF);
            }
            if (racer->airTime >= 11) {
                k = 0;
                if (racer->vel.y < 0.0f) {
                    j = -racer->vel.y * 0.09625668f;
                    k = j + RandSigned();
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                }
                n = 0;
                if (k >= 3) {
                    n = racer->wheel[0].surface == 9;
                    n += racer->wheel[1].surface == 9;
                    n += racer->wheel[2].surface == 9;
                    n += racer->wheel[3].surface == 9;
                }
                k2 = 0x3CF;
                if (n < 2) {
                    RacerRumblePulse(racer);
                    k2 = gCrashImpactSounds[k];
                }
                SoundPlayAtRacer(k2, racer, 0xFF);
                j = gAvgWheelNormal.y * 0.8f + (1.0f - gAvgWheelNormal.y);
                c = (1.0f - j) * racer->vel.y;
                if (racer->groundedWheels == 5) {
                    racer->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[1].x + gCurRacerBody->wheel[3].x) * 0.5f);
                } else if (racer->groundedWheels == 0xA) {
                    racer->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[0].x + gCurRacerBody->wheel[2].x) * 0.5f);
                }
                c *= 0.25f;
                if (!(racer->groundedWheels & 0xC)) {
                    racer->angVel.x -= c * FloatRecipSafe(gCurRacerBody->frontZ);
                } else if (!(racer->groundedWheels & 3)) {
                    racer->angVel.x -= c * FloatRecipSafe(gCurRacerBody->rearZ);
                }
                racer->vel.y *= j;
            } else {
                if (racer->airTime >= 5 && (racer->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], racer, 0xFF);
                }
            }
            if ((racer->groundedWheels == 5) | (racer->groundedWheels == 0xA) || (racer->groundedWheels == 3) | (racer->groundedWheels == 0xC)) {
                racer->twoWheelTime++;
            } else {
                if (racer->airTime == 0 && racer->twoWheelTime >= 5 && (racer->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], racer, 0xFF);
                }
                racer->twoWheelTime = 0;
            }
            racer->airTime = 0;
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
            if (gWheelSink3 > 0.0f) {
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
                q = (gWheelSink0 + gWheelSink1 + gWheelSink2 + gWheelSink3) * 0.25f;
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                gWheelSink0 -= q;
                gWheelSink1 -= q;
                gWheelSink2 -= q;
                gWheelSink3 -= q;
                j = ((gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) + (gWheelSink3 + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ)) * 0.5f;
                c = ((gWheelSink1 - gWheelSink0) * FloatRecipSafe(racer->wheel[0].localX) + (gWheelSink3 - gWheelSink2) * FloatRecipSafe(racer->wheel[2].localX)) * 0.5f;
                break;
            case 3:
                q = (gWheelSink1 + gWheelSink0) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &racer->wheel[0];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gCurWheel = &racer->wheel[1];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink1 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->rearZ);
                racer->pos.x -= q * gAvgWheelNormal.x;
                racer->pos.y -= q * gAvgWheelNormal.y;
                racer->pos.z -= q * gAvgWheelNormal.z;
                j = (gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) * 0.5f;
                c = (gWheelSink1 - gWheelSink0) * FloatRecipSafe(racer->wheel[0].localX);
                break;
            case 12:
                q = (gWheelSink3 + gWheelSink2) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &racer->wheel[2];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gCurWheel = &racer->wheel[3];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink3 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->frontZ);
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                j = (gWheelSink3 + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ) * 0.5f;
                c = (gWheelSink3 - gWheelSink2) * FloatRecipSafe(racer->wheel[2].localX);
                break;
            case 5:
                q = (gWheelSink0 + gWheelSink2) * 0.5f * FloatRecipSafe(racer->wheel[3].localX);
                racer->pos.x -= q * gAvgWheelNormal.x;
                racer->pos.y -= q * gAvgWheelNormal.y;
                racer->pos.z -= q * gAvgWheelNormal.z;
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink0 * FloatRecipSafe(racer->wheel[0].localX) + gWheelSink2 * FloatRecipSafe(racer->wheel[2].localX)) * 0.5f;
                break;
            case 10:
                q = (gWheelSink1 + gWheelSink3) * 0.5f * FloatRecipSafe(racer->wheel[2].localX);
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink3 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink1 * FloatRecipSafe(racer->wheel[1].localX) + gWheelSink3 * FloatRecipSafe(racer->wheel[3].localX)) * 0.5f;
                break;
            case 1:
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink0 * FloatRecipSafe(racer->wheel[0].localX);
                break;
            case 2:
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink1 * FloatRecipSafe(racer->wheel[1].localX);
                break;
            case 4:
                j = gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink2 * FloatRecipSafe(racer->wheel[2].localX);
                break;
            case 8:
                j = gWheelSink3 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink3 * FloatRecipSafe(racer->wheel[3].localX);
                break;
            }
            j *= 2.2557654e8f;
            c *= 2.2557654e8f;
            if (j > 5.368709e8f) {
                j *= 0.5f;
            }
            racer->angle[0] += j;
            racer->angle[2] += c;
            if (((q != 0.0f) | (j != 0.0f)) || c != 0.0f) {
                gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
                gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
                gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
                MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
                gRacerMtxPtrs[racer->index] = gCurRacerMtx;
                gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;
                gCurWheel = &racer->wheel[0];
                gCurWheelPair = &racer->wheel[1];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                gCurWheel = &racer->wheel[2];
                gCurWheelPair = &racer->wheel[3];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
            }
        } else {
            racer->twoWheelTime = 0;
            racer->airTime++;
            racer->flags |= 0x20000;
        }

        /* Speeds in the car frame. */
        racer->forwardSpeed = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
        racer->sideSpeed = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(racer->heading - gCurRacerBody->angle[1], &gPhysCos);
        lat = racer->sideSpeed * gPhysSin + racer->forwardSpeed * gPhysCos;
        if (lat < 0.0f) {
            lat = -lat;
        }
        racer->speed = lat;
        if (racer->groundedWheels != 0) {
            racer->wheelSpeed = lat + gPathBoostSpeed;
        } else if (racer->gear != 0) {
            racer->wheelSpeed = racer->rpm * FloatRecipSafe(gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio) * 0.0017453294f * racer->wheel[2].radius + racer->speedBonus;
        }
        if (racer->speed > 0.7822222f) {
            if (gPhysSin < 0.0f) {
                gUphillFactor -= gPhysSin;
            } else {
                gUphillFactor += gPhysSin;
            }
        }
        if (gUphillFactor > 1.0f) {
            gUphillFactor = 1.0f;
        }
        racer->uphill = racer->uphill * 0.67f + gUphillFactor * 0.33f;
        b = racer->accel.x * gCurRacerInvMtx->m[2][0] + racer->accel.y * gCurRacerInvMtx->m[2][1] + racer->accel.z * gCurRacerInvMtx->m[2][2];
        b += D_800881E8;
        racer->longAccel = racer->longAccel * 0.65f + b * 0.35f;
        c = racer->forwardSpeed;
        if (c < 1.0f) {
            if (c > -1.0f) {
                c = 0.0f;
            }
        }
        gCurWheel = &racer->wheel[0];
        j = c * FloatRecipSafe(racer->wheel[0].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[1];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[2];
        j = c * FloatRecipSafe(racer->wheel[2].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[3];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
    }

    /* Skid marks and dust. */
    RacerSyncBody(racer, gCurRacerBody);
    if (gCurRacerBody->flags & gObjFlagActive) {
        if (racer->nitroTimer != 0 && racer->gear > 0 && racer->forwardSpeed > 20.0f) {
            ParticleSpawnRandom(racer, 2);
            ParticleSpawnRandom(racer, 3);
            return;
        }
        fr6 = 0;
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        count = racer->flags & 0x30;
        k = racer->wheel[0].flags | racer->wheel[1].flags;
        count |= k & 4;
        if ((k & 0x20) && racer->grip[0] < 0.25f) {
            fr6 = 1;
        }
        count |= fr6;
        if (racer->flags & 2) {
            count |= gPrevFrontContacts == 0 && gFrontWheelsDown != 0;
            if (count != 0) {
                ParticleSpawnSurface(racer, 0);
                ParticleSpawnSurface(racer, 1);
            } else if (racer->speed > 1.5644444f) {
                if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                    ParticleSpawnSurface(racer, 0);
                }
                if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                    ParticleSpawnSurface(racer, 1);
                }
            }
        }
        fr7 = 0;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        k = racer->wheel[2].flags | racer->wheel[3].flags;
        count |= racer->nitroTimer >= 91;
        count |= k & 0x10;
        count |= k & 4;
        if ((k & 0x20) && racer->grip[1] < 0.25f) {
            fr7 = 1;
        }
        count |= fr7;
        count |= gRearWheelsDownPrev == 0 && gRearContacts != 0;
        if (count != 0) {
            ParticleSpawnSurface(racer, 2);
            ParticleSpawnSurface(racer, 3);
        } else if (racer->speed > 1.5644444f) {
            if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                ParticleSpawnSurface(racer, 2);
            }
            if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                ParticleSpawnSurface(racer, 3);
            }
        }
    }
}
