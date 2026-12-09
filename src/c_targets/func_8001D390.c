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
 *   gCurRacerParams->f5C per table term (3,300 -> 3,120 raw).
 * - The landing block tests unk104 >= 11 first; the sound defaults to 0x3CF
 *   before `if (n < 2)`; gSurfaceLooseFlags is s8 (lb).
 * - Engine torque: the table interpolation times the gear ratio is computed
 *   before gDriveTorque = 0 and the 0x400 tests, then e *= 100/10 in place.
 * - RacerStartSpinOut(r, 1) and RacerWrapAngles(r) take the racer only (m2c's
 *   float arguments were leftover f12 values); func_8005D190 is the sqrtf
 *   fallback of the inline sqrt.s.
 * Left: scheduling/allocation throughout (load order in the weight-transfer
 *   and four-wheel load blocks, the 0.1815/-0.2541 steering clamp that
 *   retail cross-jumps after loading the limit into one register, the
 *   (s32)(float)body->unkE8 argument), the frame (retail 224 bytes,
 *   saving s0-s8 with &gAxleForce hoisted into s8; here 208), and the per-section variable split
 *   is approximate.
 * 2026-10-22 (pass 33): 1,792/261 -> 654 raw / 140 masked.
 * - k and n are one int local except where both are live (surface index,
 *   loop counter, switch flags); r now gets s1 as in retail.
 * - Loop head: `t = r->unk20 * 0.8f * f54` after the angle copy, stored to
 *   unk114 after the table lookups (as 8002601C); unk28 cube as
 *   `b = x * x; b *= x;`.
 * - Gear interpolation: a short temp for c * 0.002f; the rpm delta reuses b;
 *   gDriveTorque = 0 before d; `d = interp; d *= ratio;`; else arm computes the
 *   interpolation into i before clearing flag 0x400; gear factor in b.
 * - gPathBoostVel/80/84 are one Vec3f (in-struct: the vel -= stores now block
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
 * before the 881A4 updates, which use D_800881D8*gTotalAxleForce*0.5f inline;
 * b2/d2/c2 row order; `gFrontWheelLoad0 = gFrontWheelLoad1 = ...` chain order (stops a
 * cross-jump); grip z scaled in place; boost multiplier per arm; swapped
 * D_800881D8 compare; table-index sum through a float local; row0 into j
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
 * `j += D_800881E8` split, `wheel->len > params->f08/f14` operand order, the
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
 * grip blocks, the g2 limit temp, the 2198 product and the tail unkE8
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
 *   unk110 += x < 0 ? -x : x; count |= ... as separate statements; flag
 *   shift through k; wheel pointers set front then rear around the normal
 *   sums (retail keeps both stores); grip blend duplicated into both arms;
 *   unkE8 held in a local; gTotalWheelLoad = -D_800903B8/-gFrontAxleBaseLoad written next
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
 * - Front block: the steer-dot j is q; b = r->unkE8 for D_80097090 is w;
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

extern s32 RacerMoveCollide(Racer *);
extern s32 RacerMoveCollideGround(Racer *);
extern s32 SoundPlayAtRacer(s32, Racer *, s32);
extern void RacerWrapAngles(Racer *);
extern void RacerSyncBody(Racer *, Body *);
extern void RacerStartNitro(Racer *);
extern float func_8001A170(Racer *);
extern float func_8001A1DC(Racer *);
extern float RacerTrackHeadingDiff(Racer *);
extern void RacerStartCrashTask(Racer *);
extern void RacerStartSpinOut(Racer *, s32);
extern s32 MathAngleFromFloat(float *);
extern void ParticleSpawnSurface(Racer *, s32);
extern void ParticleSpawnRandom(Racer *, s32);
extern void WheelFindGround(Wheel *);
extern void WheelReprojectPlane(Wheel *);
extern void RacerUpdateWheelObj(Racer *);
extern float AngleSinCos(s32, float *);
extern float AngleSinLerp(s32);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);
extern void MtxEulerTransAndInv(s32 *, float *, Mtx34 *, Mtx34 *);
extern void MtxEuler(s32 *, Mtx34 *);
extern s32 RandUpToA(s32);
extern float RandSigned(void);
extern void RacerRumblePulse(Racer *, s32);
extern float sqrtf(float);

extern float gIdleRpm;
extern float D_8006E650;
extern float gReciprocals[];
extern Mtx34 *gScratchMtx;
extern Mtx34 *gRacerMatrices;
extern Mtx34 *gRacerInvMtx;
extern Mtx34 **gRacerMtxPtrs;
extern Mtx34 **gRacerInvMtxPtrs;
extern s32 gObjFlagActive;
extern Vec3f gSurfaceGrip[];
extern const s8 gSurfaceLooseFlags[];
extern const Vec3f gSurfaceGripTyreAdj[];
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
extern float D_800881A0;
extern Vec3f gAxleForce;
extern Vec3f D_800881B0;
extern float gEngineTorque;
extern float gDriveTorque;
extern float gRpmWork;
extern float gFrontBrakeTorque;
extern float gRearBrakeTorque;
extern float D_800881D0;
extern float D_800881D4;
extern float D_800881D8;
extern float gSideDragForce;
extern float gFwdDragForce;
extern float gFwdDragSum;
extern float D_800881E8;
extern float gYawDelta;
extern float D_800903B8;
extern Vec3f gRacerForce;
extern Vec3f *gPathEdgeB;
extern s32 gFrontWheelsDown;
extern Wheel *gCurWheel;
extern s32 gSlopeEulerAngles[3];
extern float D_80094964;
extern s32 gWheelsDown;
extern Vec3f *gPathEdgeA;
extern Params *gCurRacerParams;
extern s32 gFrameParity;
extern float gWheel1GripLoad;
extern float gWheel2GripLoad;
extern float gFrontAxleBaseLoad;
extern s32 gRearWheelsDownPrev;
extern Vec3f D_80097090;
extern float gWheel3Load;
extern float D_800970A0;
extern float gRearWheelsDownRecip;
extern float gTotalLoadRecip;
extern float gWheel2Penetration;
extern Mtx34 *gCurRacerInvMtx;
extern Vec3f gAvgWheelNormal;
extern float gPhysSin;
extern float gWheel0GripLoad;
extern float gPhysCos;
extern Wheel *gCurWheelPair;
extern float gInvContacts;
extern float gWheelForce3;
extern float gFrontAxleForce;
extern float gRearAxleForce;
extern float gUphillFactor;
extern float gWheelLoad2;
extern Vec3f gRacerGroundNormal;
extern Mtx34 *gCurRacerMtx;
extern Track *gCurPath;
extern float gWheelLoad1;
extern Vec3f gBodyTorque;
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
extern Body *gCurRacerBody;
extern Vec3f gPathBoostVel;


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

    boost = r->unk2D0;
    if (r->unk2C4 > 0) {
        boost += r->unk2C4 * 0.02f;
        r->unk2C4--;
    }
    gCurRacerParams = r->params;
    gCurRacerBody = r->body;
    gCurRacerMtx = &gRacerMatrices[r->id];
    gCurRacerInvMtx = &gRacerInvMtx[r->id];
    if (r->flags & 0x10000000) {
        RacerStartNitro(r);
    }
    for (count = gPhysicsSubsteps; count > 0; count--) {
        gYawDelta = r->angle[1];
        tq = r->unk20 * 0.8f * gCurRacerParams->f54;
        gPrevFrontContacts = gBitCount2[r->unkCC & 3];
        gRearWheelsDownPrev = gBitCount2[(r->unkCC >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[r->unkC8 & 3];
        gRearContacts = gBitCount2[(r->unkC8 >> 2) & 3];
        r->unk114 = tq;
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
        if (r->unk28 >= 0.05f) {
            b = r->unk28 * r->unk28;
            b *= r->unk28;
            gFrontBrakeTorque = b * 5500.0f;
            gRearBrakeTorque = gFrontBrakeTorque;
        } else {
            gFrontBrakeTorque = 0.0f;
            gRearBrakeTorque = 0.0f;
        }
        gCurWheel = &r->wheel[2];
        if (r->gear > 0) {
            gRpmWork = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            gRpmWork *= gCurRacerParams->gear[r->gear].ratio * r->unk2D4;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else if (r->gear == -1) {
            gRpmWork = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            gRpmWork *= gCurRacerParams->gear[1].ratio * -1.5f * r->unk2D4;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else {
            gRpmWork = r->throttle * 8000.0f;
        }
        b = r->throttle * 8000.0f;
        r->unkD4 = r->unkD4 * 0.75f + gRpmWork * 0.25f;
        gRpmWork = r->unkD4;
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
            if ((r->unkC8 & 0xC) && (b = gRpmWork - b) > 0.0f) {
                gDriveTorque = 0.0f;
                c = gRpmBrakeCurve[k] * (1.0f - c) + gRpmBrakeCurve[k + 1] * c;
                c *= gCurRacerParams->gear[r->gear].ratio;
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
                gEngineTorque = gCurRacerParams->f90 * tq;
                if (r->throttle < 0.05f) {
                    gEngineTorque *= 0.0f;
                }
                b = gGearTorqueScale[r->gear] * gCurRacerParams->gear[r->gear].ratio;
                gDriveTorque = r->unk2D8 * gEngineTorque * b;
                if (r->flags & 0x400000) {
                    gDriveTorque *= 1.33f;
                }
                if (r->flags & 0x2000) {
                    gRpmWork = 750.0f;
                    r->rpm -= 1000.0f;
                }
                if (r->unk2C4 != 0) {
                    r->rpm += r->unk2C4 * 30;
                }
            }
        } else if (r->gear == -1) {
            gEngineTorque = gCurRacerParams->f90 * (gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c);
            if (r->throttle < 0.05f) {
                gEngineTorque = 0.0f;
            }
            gDriveTorque = r->unk2D8 * -1.5f * gCurRacerParams->gear[1].ratio * gEngineTorque;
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
        gFwdDragForce = r->unkE8 * 0.00175f * r->unkE8;
        if (r->unkE8 < 0.0f) {
            gFwdDragForce = -gFwdDragForce;
        }
        if (r->unkC8 == 0) {
            gFwdDragForce *= 0.5f;
        }
        gFwdDragForce *= gCurRacerParams->f58;
        gSideDragForce = r->unkEC * 0.00175f * r->unkEC;
        if (r->unkEC < 0.0f) {
            gSideDragForce = -gSideDragForce;
        }
        D_800881A0 = r->unk114 * 1.4629181e-9f;
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && D_800881A0 != 0.0f) {
            D_800881D4 = -gCurRacerParams->f40 * D_800881A0;
            D_800881D0 = FloatRecipSafe(D_800881D4);
            b = r->unkE8;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 273.77777f) {
                b = 273.77777f;
            }
            D_800881D8 = b * b * D_800881D4;
        } else {
            D_800881D4 = 0.0f;
            D_800881D8 = 0.0f;
            D_800881D0 = gFltMaxDrive;
        }
        if (D_800881D8 > r->unkDC) {
            r->unkDC = r->unkDC * 0.9f + D_800881D8 * 0.1f;
        } else {
            r->unkDC = r->unkDC * 0.4f + D_800881D8 * 0.6f;
        }

        /* Steering load split. */
        if (__builtin_abs(gCurRacerBody->angle[0]) <= 0x3FFFFFFF) {
            j = gCurRacerBody->unkE0 * 0.75f;
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            gTotalWheelLoad = -gCurRacerParams->f64 * 1.1f;
            j = r->unkE0;
            if (j > 0.55f) {
                j = 0.55f;
            } else if (j < -0.77f) {
                j = -0.77f;
            }
            c = r->unkF0 * 0.0036525426f;
            if (c > 1.0f) {
                c = 1.0f;
            }
            c = (r->unk2DC - 0.9f) * (c * 0.8f + 0.2f) + 1.0f;
            if (j > 0.18150002f) {
                j = c * (j - 0.18150002f) + 0.18150002f;
            } else if (j < -0.2541f) {
                j = c * (j - -0.2541f) + -0.2541f;
            }
            b = j * (-gCurRacerParams->f64 * 3.0f * gCurRacerParams->f30 * gPhysCos);
            gFrontAxleLoad = (gTotalWheelLoad * (-gCurRacerParams->f38 * gPhysCos - gCurRacerParams->f30 * gPhysSin) - b) * gCurRacerParams->f40;
            gRearAxleLoad = (gTotalWheelLoad * (gCurRacerParams->f34 * gPhysCos + gCurRacerParams->f30 * gPhysSin) + b) * gCurRacerParams->f40;
        } else {
            gFrontAxleLoad = gRearAxleLoad = -gCurRacerParams->f64 * 1.1f * 0.5f;
        }
        if (__builtin_abs(gCurRacerBody->angle[2]) <= 0x3FFFFFFF) {
            gRearAxleForce = -gRearAxleLoad * 0.91f;
            gFrontAxleForce = -gFrontAxleLoad * 0.91f;
            j = gCurRacerBody->unkE8;
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            o = gPhysCos * 0.5f;
            c = gCurRacerParams->f30 * gCurRacerParams->f48 * gPhysSin;
            b = r->unkDC * r->unk2DC * gCurRacerParams->f30 * gPhysCos * gFrontAxleForce * gCurRacerParams->f48;
            gFrontWheelLoad0 = gFrontAxleLoad * (o + c) - b;
            gFrontWheelLoad1 = gFrontAxleLoad * (o - c) + b;
            c = gCurRacerParams->f30 * gCurRacerParams->f50 * gPhysSin;
            b = r->unkDC * r->unk2DC * gCurRacerParams->f30 * gPhysCos * gRearAxleForce * gCurRacerParams->f50;
            gRearWheelLoad0 = gRearAxleLoad * (o + c) - b;
            gRearWheelLoad1 = gRearAxleLoad * (o - c) + b;
        } else {
            gFrontWheelLoad0 = gFrontWheelLoad1 = gFrontAxleBaseLoad * 0.5f;
            gRearWheelLoad0 = gRearWheelLoad1 = D_800903B8 * 0.5f;
        }

        /* Mean ground normal under the four wheels. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gAvgWheelNormal.x = gCurWheel->normal[0] + gCurWheelPair->normal[0];
        gAvgWheelNormal.y = gCurWheel->normal[1] + gCurWheelPair->normal[1];
        gAvgWheelNormal.z = gCurWheel->normal[2] + gCurWheelPair->normal[2];
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        gAvgWheelNormal.x += gCurWheel->normal[0] + gCurWheelPair->normal[0];
        gAvgWheelNormal.y += gCurWheel->normal[1] + gCurWheelPair->normal[1];
        gAvgWheelNormal.z += gCurWheel->normal[2] + gCurWheelPair->normal[2];
        gAvgWheelNormal.x *= 0.25f;
        gAvgWheelNormal.y *= 0.25f;
        gAvgWheelNormal.z *= 0.25f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[1], &gPhysCos);
        D_800881B0.x = D_800881D8 * 0.599991f * gPhysCos;
        D_800881B0.y = 0.0f;
        D_800881B0.z = D_800881D8 * -0.599991f * gPhysSin;
        q = D_800881B0.x * gAvgWheelNormal.x + gAvgWheelNormal.y * D_800881B0.y + D_800881B0.z * gAvgWheelNormal.z;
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
        gTotalWheelLoad = -gCurRacerParams->f64 * 1.1f;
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
        b = r->unkE0 * 0.455f;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -0.9f) {
            b = -0.9f;
        }
        c = r->unkE8 * 0.0036525426f;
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
        D_800903B8 = gTotalWheelLoad - gFrontAxleBaseLoad;
        gWheelLoad0 = gFrontAxleBaseLoad * 0.5f;
        gWheelLoad1 = gWheelLoad0;
        gWheelLoad2 = D_800903B8 * 0.5f;
        gWheel3Load = gWheelLoad2;
        gWheelLoad0 = r->unkB8 * 0.75f + gWheelLoad0 * 0.25f;
        gWheelLoad1 = r->unkBC * 0.75f + gWheelLoad1 * 0.25f;
        gWheelLoad2 = r->unkC0 * 0.75f + gWheelLoad2 * 0.25f;
        gWheel3Load = r->unkC4 * 0.75f + gWheel3Load * 0.25f;
        r->unkB8 = gWheelLoad0;
        r->unkBC = gWheelLoad1;
        r->unkC0 = gWheelLoad2;
        r->unkC4 = gWheel3Load;
        gWheel0GripLoad = -gWheelLoad0 * 0.91f;
        gWheel1GripLoad = -gWheelLoad1 * 0.91f;
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        D_800903B8 = -gRearAxleForce * 1.1f;
        gTotalLoadRecip = FloatRecipSafe(gTotalAxleForce);
        j = r->grip[0] * r->grip[0];
        D_800881D8 *= j * 0.75f + 0.25f;
        D_800881B0.x = D_800881D8 * gPhysCos;
        D_800881B0.y = 0.0f;
        D_800881B0.z = -D_800881D8 * gPhysSin;
        gRacerForce.x = D_800881D8 * gTotalAxleForce * gCurRacerMtx->m[0][0];
        gRacerForce.y = 0.0f;
        gRacerForce.z = D_800881D8 * gTotalAxleForce * gCurRacerMtx->m[2][0];
        gRacerForce.x -= gSideDragForce * gCurRacerMtx->m[0][0] + gFwdDragForce * gCurRacerMtx->m[0][2];
        gRacerForce.z -= gSideDragForce * gCurRacerMtx->m[2][0] + gFwdDragForce * gCurRacerMtx->m[2][2];
        if (r->vel[1] < 0.0f) {
            if (r->unk104 >= 5) {
                if (r->vel[1] < -273.77777f) {
                    r->vel[1] = -273.77777f;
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
            D_80094964 = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal[0];
                gRacerGroundNormal.y += gCurWheel->normal[1];
                gRacerGroundNormal.z += gCurWheel->normal[2];
                c = -gCurWheel->len * gCurRacerParams->f94;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->f34;
                    D_80094964 += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->f44;
                } else {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f18 * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->f34;
                    gBodyTorque.z -= q * gCurRacerParams->f44;
                }
            } else {
                fr1 = gFrontWheelLoad0 * 0.91f;
                gRacerForce.y += (fr1 - gCurRacerParams->f18) * 1.375f;
                q = (fr1 - 2.0f * gCurRacerParams->f18) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->f34;
                gBodyTorque.z -= q * gCurRacerParams->f44;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal[0];
                gRacerGroundNormal.y += gCurWheelPair->normal[1];
                gRacerGroundNormal.z += gCurWheelPair->normal[2];
                c = -gCurWheelPair->len * gCurRacerParams->f94;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->f34;
                    D_80094964 += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->f44;
                } else {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f18 * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->f34;
                    gBodyTorque.z += q * gCurRacerParams->f44;
                }
            } else {
                fr2 = gFrontWheelLoad1 * 0.91f;
                gRacerForce.y += (fr2 - gCurRacerParams->f18) * 1.375f;
                q = (fr2 - 2.0f * gCurRacerParams->f18) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->f34;
                gBodyTorque.z += q * gCurRacerParams->f44;
            }
            bscale = gInvFrontContacts;
            gRacerGroundNormal.x *= bscale;
            gRacerGroundNormal.y *= bscale;
            gRacerGroundNormal.z *= bscale;
            gAxleGripPeak *= bscale;
            gAxleGripSlide *= bscale;
            gAxleRollDrag *= bscale;
            gRacerForce.y += D_80094964 * gCurRacerMtx->m[1][1];
            gPhysSin = AngleSinCosLerp(r->unk114, &gPhysCos);
            rx = r->unkEC + r->angvel[1] * gCurRacerParams->f34;
            w = r->unkE8;
            D_80097090.x = rx * gPhysCos - w * gPhysSin;
            D_80097090.z = rx * gPhysSin + w * gPhysCos;
            q = D_800881B0.x * gRacerGroundNormal.x + D_800881B0.z * gRacerGroundNormal.z;
            D_80094964 = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->f18 * 1.1f;
            if (q < 0.0f) {
                D_80094964 -= q * gFrontAxleForce;
            }
            q = r->vel[0] * gRacerGroundNormal.x + r->vel[1] * gRacerGroundNormal.y + r->vel[2] * gRacerGroundNormal.z;
            if (q < 0.0f) {
                D_80094964 -= q * gFrontAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            gRacerForce.y += (gFrontWheelLoad0 + gFrontWheelLoad1) * gRacerGroundNormal.y;
            gTotalWheelLoad = -gFrontAxleBaseLoad;
            gTotalWheelLoad += gFrontWheelsDown * gCurRacerParams->f18 * 1.1f;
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
            gAxleForce.x -= D_800881D8 * gTotalAxleForce * 0.5f * gPhysCos;
            gAxleForce.z += D_800881D8 * gTotalAxleForce * 0.5f * gPhysSin;
            gRacerForce.z += dz3;
            if (r->grip[0] < 0.95f) {
                gAxleGrip = r->grip[0] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            rx = r->grip[0] * D_80097090.x * gFrontAxleForce;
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
            w = D_80097090.z * gFrontAxleForce;
            if (gFrontBrakeTorque > 0.0f) {
                w += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gFrontBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->f14) + gTotalWheelLoad * gAxleRollDrag;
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
            b = D_80094964 * gAxleGrip * boost;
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
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->f1C * FloatRecipSafe(gCurWheel->f14) + gEngineTorque;
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->f14);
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
            j = gEngineTorque * gCurWheel->f14 * gCurRacerParams->f20 * 0.5f;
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
            fr0 = gCurRacerParams->f18 * 2.2f;
            o2 = gFrontWheelLoad0 + gFrontWheelLoad1 - fr0;
            D_80094964 = fr0;
            gRacerForce.y += o2 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x += o2 * gCurRacerParams->f3C;
            } else {
                q = -fr0;
                gBodyTorque.x += q * gCurRacerParams->f34;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            b = gFrontBrakeTorque * gCurRacerParams->f20 * 0.5f;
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
            D_80094964 = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal[0];
                gRacerGroundNormal.y += gCurWheel->normal[1];
                gRacerGroundNormal.z += gCurWheel->normal[2];
                c = -gCurWheel->len * gCurRacerParams->fA0;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->f38;
                    D_80094964 += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->f4C;
                } else {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f24 * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->f38;
                    gBodyTorque.z -= q * gCurRacerParams->f4C;
                }
            } else {
                fr4 = gRearWheelLoad0 * 0.91f;
                gRacerForce.y += (fr4 - gCurRacerParams->f24) * 1.375f;
                q = (fr4 - 2.0f * gCurRacerParams->f24) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->f38;
                gBodyTorque.z -= q * gCurRacerParams->f4C;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal[0];
                gRacerGroundNormal.y += gCurWheelPair->normal[1];
                gRacerGroundNormal.z += gCurWheelPair->normal[2];
                c = -gCurWheelPair->len * gCurRacerParams->fA0;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->f5C * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->f38;
                    D_80094964 += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->f4C;
                } else {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f24 * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->f38;
                    gBodyTorque.z += q * gCurRacerParams->f4C;
                }
            } else {
                fr5 = gRearWheelLoad1 * 0.91f;
                gRacerForce.y += (fr5 - gCurRacerParams->f24) * 1.375f;
                q = (fr5 - 2.0f * gCurRacerParams->f24) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->f38;
                gBodyTorque.z += q * gCurRacerParams->f4C;
            }
            spd = gRearWheelsDownRecip;
            gRacerGroundNormal.x *= spd;
            gRacerGroundNormal.y *= spd;
            gRacerGroundNormal.z *= spd;
            gAxleGripPeak *= spd;
            gAxleGripSlide *= spd;
            gRacerForce.y += D_80094964 * gCurRacerMtx->m[1][1];
            D_80097090.x = r->unkEC + r->angvel[1] * gCurRacerParams->f38;
            D_80097090.z = r->unkE8;
            q = D_800881B0.x * gRacerGroundNormal.x + D_800881B0.z * gRacerGroundNormal.z;
            gAxleRollDrag *= spd;
            D_80094964 = -D_800903B8 + 2.0f * gCurRacerParams->f24 * 1.1f;
            if (q < 0.0f) {
                D_80094964 -= q * gRearAxleForce;
            }
            q = r->vel[0] * gRacerGroundNormal.x + r->vel[1] * gRacerGroundNormal.y + r->vel[2] * gRacerGroundNormal.z;
            if (q < 0.0f) {
                D_80094964 -= q * gRearAxleForce;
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
            gTotalWheelLoad = -D_800903B8;
            gTotalWheelLoad += gRearContacts * gCurRacerParams->f24 * 1.1f;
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
            b = gDriveTorque * FloatRecipSafe(gCurWheel->f14);
            gAxleForce.z += b;
            rx = r->grip[1] * D_80097090.x * gRearAxleForce;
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
            g2 = D_80097090.z * gRearAxleForce;
            gAxleForce.x -= b;
            if (gRearBrakeTorque > 0.0f) {
                g2 += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gRearBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->f14) + gTotalWheelLoad * gAxleRollDrag;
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
            gAxleForce.x -= D_800881D8 * gTotalAxleForce * 0.5f;
            rx = gAxleForce.x * 0.67f;
            rx *= rx;
            w = gAxleForce.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = D_80094964 * gAxleGrip * boost;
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
                g2 = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->f28 * FloatRecipSafe(gCurWheel->f14) + gEngineTorque;
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->f14);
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
            b = gEngineTorque * gCurWheel->f14 * gCurRacerParams->f2C * 0.5f;
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            if (((gCurWheel->flags >> 4) & 1) & (b > 0.0f)) {
                if (r->gear > 0) {
                    c = 572.95776f;
                    c *= gCurRacerParams->gear[r->gear].ratio * r->unk2D4;
                    gRpmWork = D_80097090.z * FloatRecipSafe(gCurWheel->f14) * c;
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
            ax2 = gCurRacerParams->f24 * 2.2f;
            a3 = gRearWheelLoad0 + gRearWheelLoad1 - ax2;
            D_80094964 = ax2;
            gRacerForce.y += a3 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x -= a3 * gCurRacerParams->f3C;
            } else {
                q = -ax2;
                gBodyTorque.x += q * gCurRacerParams->f38;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            if (gDriveTorque >= gRearBrakeTorque) {
                if (gDriveTorque > 0.0f) {
                    gCurWheel->flags |= 0x10;
                    gCurWheelPair->flags |= 0x10;
                }
                b = (gDriveTorque - gRearBrakeTorque) * gCurRacerParams->f2C * 0.5f;
            } else {
                gCurWheel->flags |= 0x20;
                gCurWheelPair->flags |= 0x20;
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
                b = (gRearBrakeTorque - gDriveTorque) * gCurRacerParams->f2C * 0.5f;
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
            r->angvel[1] *= 1.0f - gGripSum * 0.08f;
            b = r->grip[0] - r->grip[1];
            if (b > 0.0f) {
                b *= r->unk20 * 0.005f;
                if (r->unkE8 > 0.0f) {
                    r->angvel[1] += b;
                } else {
                    r->angvel[1] -= b;
                }
                if (r->angvel[1] > 0.18f) {
                    r->angvel[1] = 0.18f;
                }
                if (r->angvel[1] < -0.18f) {
                    r->angvel[1] = -0.18f;
                }
            }
            j = r->grip[0] * r->grip[0];
            D_800881A0 *= j * 0.75f + 0.25f;
            D_800881D4 = -gCurRacerParams->f40 * D_800881A0;
            D_800881A0 = -gPhysicsStep * r->unkE8 * D_800881D4 * 6.8356525e8f;
            r->angle[1] += D_800881A0;
        }
        if (gWheelsDown != 0) {
            if ((r->flags & 2) && gFrontWheelsDown != 0) {
                gPhysSin = AngleSinCosLerp(r->unk114, &gPhysCos);
                gRacerGroundNormal.x = gCurRacerMtx->m[0][0] * gPhysCos - gCurRacerMtx->m[0][2] * gPhysSin;
                gRacerGroundNormal.y = gCurRacerMtx->m[1][0] * gPhysCos - gCurRacerMtx->m[1][2] * gPhysSin;
                gRacerGroundNormal.z = gCurRacerMtx->m[2][0] * gPhysCos - gCurRacerMtx->m[2][2] * gPhysSin;
                if (r->unkC8 & 1) {
                    gCurWheel = &r->wheel[0];
                    j = gCurWheel->normal[0] * gRacerGroundNormal.x + gCurWheel->normal[1] * gRacerGroundNormal.y + gCurWheel->normal[2] * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    D_8006E650 += j * 1.4142271f;
                }
                if (r->unkC8 & 2) {
                    gCurWheel = &r->wheel[1];
                    j = gCurWheel->normal[0] * gRacerGroundNormal.x + gCurWheel->normal[1] * gRacerGroundNormal.y + gCurWheel->normal[2] * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    D_8006E650 += j * 1.4142271f;
                }
            }
            if (gWheelsDown < 3) {
                j = gAvgWheelNormal.x * gCurRacerInvMtx->m[0][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[0][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[0][2];
                q = gAvgWheelNormal.x * gCurRacerInvMtx->m[1][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[1][2];
                w = gAvgWheelNormal.x * gCurRacerInvMtx->m[2][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[2][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[2][2];
                j = AngleSinLerp(AngleAtan2Lerp(j, q));
                c = AngleSinLerp(AngleAtan2Lerp(w, q));
                q = (gCurRacerParams->f64 + gCurRacerParams->f18 + gCurRacerParams->f24) * 0.66f;
                if (j > 0.0f) {
                    if (!(r->unkC8 & 5) && gBodyTorque.z <= 0.0f) {
                        gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->f44 + gCurRacerParams->f4C);
                    }
                } else if (j < 0.0f && !(r->unkC8 & 0xA) && gBodyTorque.z >= 0.0f) {
                    gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->f44 + gCurRacerParams->f4C);
                }
                if (c > 0.0f) {
                    if (!(r->unkC8 & 3) && gBodyTorque.x >= 0.0f) {
                        gBodyTorque.x -= c * q * gCurRacerParams->f3C;
                    }
                } else if (c < 0.0f && !(r->unkC8 & 0xC) && gBodyTorque.x <= 0.0f) {
                    gBodyTorque.x -= c * q * gCurRacerParams->f3C;
                }
            }
        } else {
            if ((r->angvel[0] < 0.0f) == (gBodyTorque.x < 0.0f)) {
                gBodyTorque.x *= 0.5f;
            } else if (r->angvel[0] > 0.0f) {
                j = gCurRacerParams->f68 * -0.05f * r->angvel[0];
                if (j < gBodyTorque.x) {
                    gBodyTorque.x = j;
                }
            }
            if ((r->angvel[2] < 0.0f) == (gBodyTorque.z < 0.0f)) {
                gBodyTorque.z *= 0.25f;
            } else {
                j = gCurRacerParams->f78 * -0.2f * r->angvel[2];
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
                c = func_8001A170(r);
                if (c < r->unkE8 + b) {
                    b = c - r->unkE8;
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
        if ((gAxleForce.x < 0.0f) == (r->unkEC < 0.0f)) {
            if (r->unkEC < 0.0f) {
                c = -r->unkEC * 0.0036525426f;
            } else {
                c = r->unkEC * 0.0036525426f;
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
        r->accel[0] = gRacerForce.x * gTotalLoadRecip;
        r->accel[1] = gRacerForce.y * gTotalLoadRecip;
        r->accel[2] = gRacerForce.z * gTotalLoadRecip;
        r->vel[0] += gPhysicsStep * r->accel[0];
        r->vel[1] += gPhysicsStep * r->accel[1];
        r->vel[2] += gPhysicsStep * r->accel[2];
        r->angaccel[0] = gBodyTorque.x * gCurRacerParams->f6C;
        r->angaccel[1] = gBodyTorque.y * gCurRacerParams->f74;
        r->angaccel[2] = gBodyTorque.z * gCurRacerParams->gear[0].ratio;
        r->angvel[0] += gPhysicsStep * r->angaccel[0];
        r->angvel[1] += gPhysicsStep * r->angaccel[1];
        r->angvel[2] += gPhysicsStep * r->angaccel[2];
        if (r->angvel[1] > 0.18f) {
            r->angvel[1] = 0.18f;
        } else if (r->angvel[1] < -0.18f) {
            r->angvel[1] = -0.18f;
        }
        if (!(r->flags & 0x10)) {
            b = r->angvel[1];
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 0.06f) {
                RacerStartSpinOut(r, 1);
            }
        }
        if (gWheelsDown != 0) {
            if (gFrontWheelsDown != 0 && gRearContacts != 0) {
                D_80097090.x = r->vel[0] * gCurRacerInvMtx->m[0][0] + r->vel[1] * gCurRacerInvMtx->m[0][1] + r->vel[2] * gCurRacerInvMtx->m[0][2];
                D_80097090.y = r->vel[0] * gCurRacerInvMtx->m[1][0] + r->vel[1] * gCurRacerInvMtx->m[1][1] + r->vel[2] * gCurRacerInvMtx->m[1][2];
                D_80097090.z = r->vel[0] * gCurRacerInvMtx->m[2][0] + r->vel[1] * gCurRacerInvMtx->m[2][1] + r->vel[2] * gCurRacerInvMtx->m[2][2];
                if (D_80097090.y < 0.0f) {
                    j = gCurRacerParams->f98 * gCurRacerParams->f98;
                    j *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
                } else {
                    j = gCurRacerParams->f9C * gCurRacerParams->fA8;
                }
                D_80097090.y *= j;
                r->vel[0] = D_80097090.x * gCurRacerMtx->m[0][0] + D_80097090.y * gCurRacerMtx->m[0][1] + D_80097090.z * gCurRacerMtx->m[0][2];
                r->vel[1] = D_80097090.x * gCurRacerMtx->m[1][0] + D_80097090.y * gCurRacerMtx->m[1][1] + D_80097090.z * gCurRacerMtx->m[1][2];
                r->vel[2] = D_80097090.x * gCurRacerMtx->m[2][0] + D_80097090.y * gCurRacerMtx->m[2][1] + D_80097090.z * gCurRacerMtx->m[2][2];
            }
            if (r->angvel[0] > 0.0f) {
                r->angvel[0] *= gCurRacerParams->f98 * gCurRacerParams->f98;
                r->angvel[0] *= gCurRacerParams->fA8 * gCurRacerParams->fA8;
            } else {
                r->angvel[0] *= gCurRacerParams->f9C * gCurRacerParams->f9C;
                r->angvel[0] *= gCurRacerParams->fA4 * gCurRacerParams->fA4;
            }
            if ((r->angvel[2] < 0.0f) == (r->angle[2] < 0.0f)
                || (r->angvel[2] > 0.0f && (r->unkC8 & 5))
                || (r->angvel[2] < 0.0f && (r->unkC8 & 0xA))) {
                r->angvel[2] *= gCurRacerParams->f98 * gCurRacerParams->fA4;
                r->angvel[2] *= gCurRacerParams->f9C * gCurRacerParams->fA8;
            }
        }

        /* Suspension. */
        b = r->angvel[0];
        c = r->angvel[2];
        gCurWheel = &r->wheel[0];
        q = r->vel[0] * gCurRacerInvMtx->m[1][0] + r->vel[1] * gCurRacerInvMtx->m[1][1] + r->vel[2] * gCurRacerInvMtx->m[1][2];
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
        D_80094964 = b * gCurRacerBody->frontZ - c * gCurWheel->x + q;
        gAxleForce.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * gAxleForce.y;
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
        D_80094964 = b * gCurRacerBody->frontZ - c * gCurWheel->x + q;
        gAxleForce.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * gAxleForce.y;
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
        D_80094964 = b * gCurRacerBody->rearZ - c * gCurWheel->x + q;
        gAxleForce.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * gAxleForce.y;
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
        D_80094964 = b * gCurRacerBody->rearZ - c * gCurWheel->x + q;
        gAxleForce.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * gAxleForce.y;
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

        r->angle[0] += gPhysicsStep * r->angvel[0] * 6.8356525e8f;
        r->angle[1] += gPhysicsStep * r->angvel[1] * 6.8356525e8f;
        r->angle[2] += gPhysicsStep * r->angvel[2] * 6.8356525e8f;
        RacerWrapAngles(r);
        UpdateOrientation(r);
        if (r->unkC8 & 0xC) {
            b = gPathEdgeA[r->unk40].y + gPathEdgeB[r->unk40].y;
            b -= gPathEdgeA[r->unk3C].y + gPathEdgeB[r->unk3C].y;
            gSlopeEulerAngles[0] = AngleAtan2Lerp(b * 0.5f, gCurPath->height[r->unk40] - gCurPath->height[r->unk3C]);
            gSlopeEulerAngles[1] = gCurRacerBody->angle[1];
            gSlopeEulerAngles[2] = 0;
            MtxEuler(gSlopeEulerAngles, gScratchMtx);
            e2 = r->unk2E4 * r->unkF0 * func_8001A1DC(r);
            gPathBoostVel.x = e2 * gScratchMtx->m[0][2];
            gPathBoostVel.y = e2 * gScratchMtx->m[1][2];
            D_800970A0 = e2;
            gPathBoostVel.z = e2 * gScratchMtx->m[2][2];
        } else {
            gPathBoostVel.x = 0.0f;
            gPathBoostVel.y = 0.0f;
            gPathBoostVel.z = 0.0f;
            D_800970A0 = 0.0f;
        }
        r->vel[0] += gPathBoostVel.x;
        r->vel[1] += gPathBoostVel.y;
        r->vel[2] += gPathBoostVel.z;
        if (!(count & 1)) {
            res = RacerMoveCollide(r);
        } else {
            res = RacerMoveCollideGround(r);
        }
        if (res != 0) {
            UpdateOrientation(r);
        }
        r->vel[0] -= gPathBoostVel.x;
        r->vel[1] -= gPathBoostVel.y;
        r->vel[2] -= gPathBoostVel.z;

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
            r->unk110 += gYawDelta < 0.0f ? -gYawDelta : gYawDelta;
            if ((gFrameParity != 0) & (count == 1)) {
                gYawDelta = 360.0f - r->unk110;
                while (gYawDelta > 360.0f) {
                    gYawDelta -= 360.0f;
                }
                b = RacerTrackHeadingDiff(r);
                if ((r->angvel[1] < 0.0f) != (b < 0.0f)) {
                    b = b < 0.0f ? b + 360.0f : 360.0f - b;
                } else {
                    b = b < 0.0f ? -b : b;
                }
                r->unk110 += gYawDelta - b;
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
                    RacerStartCrashTask(r);
                }
            }
        }
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + r->pos[0];
        gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
        gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + r->pos[1];
        gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
        gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + r->pos[2];
        gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
        gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + r->pos[0];
        gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
        gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + r->pos[1];
        gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
        gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + r->pos[2];
        gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
        gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
        if (!(count & 1)) {
            if (r->flags & 0x02000000) {
                RacerUpdateWheelObj(r);
            }
            WheelFindGround(&r->wheel[0]);
        } else {
            WheelReprojectPlane(&r->wheel[0]);
        }
        r->unkCC = r->unkC8;
        r->unkC8 = 0;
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
        q = gCurWheel->ground;
        b = gCurWheel->pos[1] - q;
        if (b > 0.0f) {
            b *= c; tq = (r->unk2CC * 0.4f + 0.1f) * gCurRacerParams->f08;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->f08 < gCurWheel->len + b) {
                b = gCurRacerParams->f08 - gCurWheel->len;
            }
            gCurWheel->len += b;
            gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
            gCurWheel->pos[1] -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->pos[1] <= q + 5.344f) {
            b = gCurWheel->pos[1] - q;
            if (b < 0.0f) {
                gWheelSink0 = -b;
                b = gWheelSink0 * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            r->unkC8 |= 1;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->ground;
        j = gCurWheel->pos[1] - q;
        if (j > 0.0f) {
            j *= c; tq = (r->unk2CC * 0.4f + 0.1f) * gCurRacerParams->f08;
            if (tq < j) {
                j = tq;
            }
            if (gCurRacerParams->f08 < gCurWheel->len + j) {
                j = gCurRacerParams->f08 - gCurWheel->len;
            }
            gCurWheel->len += j;
            gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
            gCurWheel->pos[1] -= j * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->pos[1] <= q + 5.344f) {
            j = gCurWheel->pos[1] - q;
            if (j < 0.0f) {
                gWheelSink1 = -j;
                j = gWheelSink1 * 0.33f * c;
                if (gCurWheel->len - j < gCurRacerParams->f04) {
                    j = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= j;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                gWheelSink1 -= j * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            r->unkC8 |= 2;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->ground;
        b = gCurWheel->pos[1] - q;
        if (b > 0.0f) {
            b *= c; i2 = (r->unk2CC * 0.4f + 0.1f) * gCurRacerParams->f14;
            if (i2 < b) {
                b = i2;
            }
            if (gCurRacerParams->f14 < gCurWheel->len + b) {
                b = gCurRacerParams->f14 - gCurWheel->len;
            }
            gCurWheel->len += b;
            gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
            gCurWheel->pos[1] -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->pos[1] <= q + 5.344f) {
            b = gCurWheel->pos[1] - q;
            if (b < 0.0f) {
                gWheelSink2 = -b;
                b = gWheelSink2 * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                gWheelSink2 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            r->unkC8 |= 4;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &r->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            r->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->ground;
        b = gCurWheel->pos[1] - q;
        if (b > 0.0f) {
            b *= c; tq = (r->unk2CC * 0.4f + 0.1f) * gCurRacerParams->f14;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->f14 < gCurWheel->len + b) {
                b = gCurRacerParams->f14 - gCurWheel->len;
            }
            gCurWheel->len += b;
            gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
            gCurWheel->pos[1] -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->pos[1] <= q + 5.344f) {
            b = gCurWheel->pos[1] - q;
            if (b < 0.0f) {
                gWheel2Penetration = -b;
                b = gWheel2Penetration * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                gWheel2Penetration -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->f18 < 0.0f) {
                gCurWheel->f18 = 0.0f;
            }
            r->unkC8 |= 8;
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
        if (r->unkC8 != 0) {
            if (!(r->flags & 0x08000000)) {
                if (j - c > 0.0f) {
                    r->flags |= 0x08000000;
                    if (r->unk104 >= 11) {
                        j *= 0.1f;
                    } else {
                        j = 0.2f;
                    }
                    if (r->unk2BC != 0) {
                        j *= 0.5f;
                    }
                    j = 1.0f - ((1.0f - gCurRacerParams->f5C) * 0.5f + 0.5f) * j;
                    r->vel[0] *= j;
                    r->vel[2] *= j;
                }
            } else if (j < 1.0f) {
                r->flags &= 0xF7FFFFFF;
            }
        } else if (j < 1.0f || r->unk104 >= 121) {
            r->flags &= 0xF7FFFFFF;
        }

        if (r->unkC8 != 0) {
            if (r->unkCC == 0 && (r->angvel[1] > 0.06f || r->angvel[1] < -0.06f)) {
                r->flags |= 0x10;
                r->grip[0] = 0.0f;
                r->grip[1] = 0.0f;
                r->vel[0] *= 0.5f;
                r->vel[2] *= 0.5f;
                r->wheel[0].flags |= 4;
                r->wheel[1].flags |= 4;
                r->wheel[2].flags |= 4;
                r->wheel[3].flags |= 4;
                SoundPlayAtRacer(gSpinOutSound, r, 0xFF);
            }
            if (r->unk104 >= 11) {
                k = 0;
                if (r->vel[1] < 0.0f) {
                    j = -r->vel[1] * 0.09625668f;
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
                c = (1.0f - j) * r->vel[1];
                if (r->unkC8 == 5) {
                    r->angvel[2] -= c * FloatRecipSafe((gCurRacerBody->unk94 + gCurRacerBody->unkBC) * 0.5f);
                } else if (r->unkC8 == 0xA) {
                    r->angvel[2] -= c * FloatRecipSafe((gCurRacerBody->unk80 + gCurRacerBody->unkA8) * 0.5f);
                }
                c *= 0.25f;
                if (!(r->unkC8 & 0xC)) {
                    r->angvel[0] -= c * FloatRecipSafe(gCurRacerBody->frontZ);
                } else if (!(r->unkC8 & 3)) {
                    r->angvel[0] -= c * FloatRecipSafe(gCurRacerBody->rearZ);
                }
                r->vel[1] *= j;
            } else {
                if (r->unk104 >= 5 && (r->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], r, 0xFF);
                }
            }
            if ((r->unkC8 == 5) | (r->unkC8 == 0xA) || (r->unkC8 == 3) | (r->unkC8 == 0xC)) {
                r->unkD0++;
            } else {
                if (r->unk104 == 0 && r->unkD0 >= 5 && (r->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], r, 0xFF);
                }
                r->unkD0 = 0;
            }
            r->unk104 = 0;
            gCurWheel = &r->wheel[0];
            gCurWheelPair = &r->wheel[1];
            gAvgWheelNormal.x = gCurWheel->normal[0] + gCurWheelPair->normal[0];
            gAvgWheelNormal.y = gCurWheel->normal[1] + gCurWheelPair->normal[1];
            gAvgWheelNormal.z = gCurWheel->normal[2] + gCurWheelPair->normal[2];
            gCurWheel = &r->wheel[2];
            gCurWheelPair = &r->wheel[3];
            gAvgWheelNormal.x += gCurWheel->normal[0] + gCurWheelPair->normal[0];
            gAvgWheelNormal.y += gCurWheel->normal[1] + gCurWheelPair->normal[1];
            gAvgWheelNormal.z += gCurWheel->normal[2] + gCurWheelPair->normal[2];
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
                r->pos[0] += q * gAvgWheelNormal.x;
                r->pos[1] += q * gAvgWheelNormal.y;
                r->pos[2] += q * gAvgWheelNormal.z;
                gWheelSink0 -= q;
                gWheelSink1 -= q;
                gWheelSink2 -= q;
                gWheel2Penetration -= q;
                j = ((gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) + (gWheel2Penetration + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ)) * 0.5f;
                c = ((gWheelSink1 - gWheelSink0) * FloatRecipSafe(r->wheel[0].x) + (gWheel2Penetration - gWheelSink2) * FloatRecipSafe(r->wheel[2].x)) * 0.5f;
                break;
            case 3:
                q = (gWheelSink1 + gWheelSink0) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[0];
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                gCurWheel = &r->wheel[1];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                gWheelSink1 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->rearZ);
                r->pos[0] -= q * gAvgWheelNormal.x;
                r->pos[1] -= q * gAvgWheelNormal.y;
                r->pos[2] -= q * gAvgWheelNormal.z;
                j = (gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) * 0.5f;
                c = (gWheelSink1 - gWheelSink0) * FloatRecipSafe(r->wheel[0].x);
                break;
            case 12:
                q = (gWheel2Penetration + gWheelSink2) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[2];
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                gCurWheel = &r->wheel[3];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                gWheel2Penetration -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->frontZ);
                r->pos[0] += q * gAvgWheelNormal.x;
                r->pos[1] += q * gAvgWheelNormal.y;
                r->pos[2] += q * gAvgWheelNormal.z;
                j = (gWheel2Penetration + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ) * 0.5f;
                c = (gWheel2Penetration - gWheelSink2) * FloatRecipSafe(r->wheel[2].x);
                break;
            case 5:
                q = (gWheelSink0 + gWheelSink2) * 0.5f * FloatRecipSafe(r->wheel[3].x);
                r->pos[0] -= q * gAvgWheelNormal.x;
                r->pos[1] -= q * gAvgWheelNormal.y;
                r->pos[2] -= q * gAvgWheelNormal.z;
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink0 * FloatRecipSafe(r->wheel[0].x) + gWheelSink2 * FloatRecipSafe(r->wheel[2].x)) * 0.5f;
                break;
            case 10:
                q = (gWheelSink1 + gWheel2Penetration) * 0.5f * FloatRecipSafe(r->wheel[2].x);
                r->pos[0] += q * gAvgWheelNormal.x;
                r->pos[1] += q * gAvgWheelNormal.y;
                r->pos[2] += q * gAvgWheelNormal.z;
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheel2Penetration * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink1 * FloatRecipSafe(r->wheel[1].x) + gWheel2Penetration * FloatRecipSafe(r->wheel[3].x)) * 0.5f;
                break;
            case 1:
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink0 * FloatRecipSafe(r->wheel[0].x);
                break;
            case 2:
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink1 * FloatRecipSafe(r->wheel[1].x);
                break;
            case 4:
                j = gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink2 * FloatRecipSafe(r->wheel[2].x);
                break;
            case 8:
                j = gWheel2Penetration * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheel2Penetration * FloatRecipSafe(r->wheel[3].x);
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
                MtxEulerTransAndInv(gCurRacerBody->angle, r->pos, gCurRacerMtx, gCurRacerInvMtx);
                gRacerMtxPtrs[r->id] = gCurRacerMtx;
                gRacerInvMtxPtrs[r->id] = gCurRacerInvMtx;
                gCurWheel = &r->wheel[0];
                gCurWheelPair = &r->wheel[1];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + r->pos[0];
                gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
                gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + r->pos[1];
                gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
                gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + r->pos[2];
                gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->frontY) + w;
                gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->frontY) + w;
                gCurWheel = &r->wheel[2];
                gCurWheelPair = &r->wheel[3];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + r->pos[0];
                gCurWheel->pos[0] = gCurRacerMtx->m[0][0] * gCurWheel->x + gCurRacerMtx->m[0][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
                gCurWheelPair->pos[0] = gCurRacerMtx->m[0][0] * gCurWheelPair->x + gCurRacerMtx->m[0][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + r->pos[1];
                gCurWheel->pos[1] = gCurRacerMtx->m[1][0] * gCurWheel->x + gCurRacerMtx->m[1][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
                gCurWheelPair->pos[1] = gCurRacerMtx->m[1][0] * gCurWheelPair->x + gCurRacerMtx->m[1][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + r->pos[2];
                gCurWheel->pos[2] = gCurRacerMtx->m[2][0] * gCurWheel->x + gCurRacerMtx->m[2][1] * (gCurWheel->y - gCurRacerBody->rearY) + w;
                gCurWheelPair->pos[2] = gCurRacerMtx->m[2][0] * gCurWheelPair->x + gCurRacerMtx->m[2][1] * (gCurWheelPair->y - gCurRacerBody->rearY) + w;
            }
        } else {
            r->unkD0 = 0;
            r->unk104++;
            r->flags |= 0x20000;
        }

        /* Speeds in the car frame. */
        r->unkE8 = r->vel[0] * gCurRacerInvMtx->m[2][0] + r->vel[1] * gCurRacerInvMtx->m[2][1] + r->vel[2] * gCurRacerInvMtx->m[2][2];
        r->unkEC = r->vel[0] * gCurRacerInvMtx->m[0][0] + r->vel[1] * gCurRacerInvMtx->m[0][1] + r->vel[2] * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(r->unkF8 - gCurRacerBody->angle[1], &gPhysCos);
        lat = r->unkEC * gPhysSin + r->unkE8 * gPhysCos;
        if (lat < 0.0f) {
            lat = -lat;
        }
        r->unkF0 = lat;
        if (r->unkC8 != 0) {
            r->unkF4 = lat + D_800970A0;
        } else if (r->gear != 0) {
            r->unkF4 = r->rpm * FloatRecipSafe(gCurRacerParams->gear[r->gear].ratio * r->unk2D4) * 0.0017453294f * r->wheel[2].f14 + r->unk2E4;
        }
        if (r->unkF0 > 0.7822222f) {
            if (gPhysSin < 0.0f) {
                gUphillFactor -= gPhysSin;
            } else {
                gUphillFactor += gPhysSin;
            }
        }
        if (gUphillFactor > 1.0f) {
            gUphillFactor = 1.0f;
        }
        r->unkE4 = r->unkE4 * 0.67f + gUphillFactor * 0.33f;
        b = r->accel[0] * gCurRacerInvMtx->m[2][0] + r->accel[1] * gCurRacerInvMtx->m[2][1] + r->accel[2] * gCurRacerInvMtx->m[2][2];
        b += D_800881E8;
        r->unkE0 = r->unkE0 * 0.65f + b * 0.35f;
        c = r->unkE8;
        if (c < 1.0f) {
            if (c > -1.0f) {
                c = 0.0f;
            }
        }
        gCurWheel = &r->wheel[0];
        j = c * FloatRecipSafe(r->wheel[0].f14);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &r->wheel[1];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &r->wheel[2];
        j = c * FloatRecipSafe(r->wheel[2].f14);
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
    if (gCurRacerBody->unk14 & gObjFlagActive) {
        if (r->unk2BC != 0 && r->gear > 0 && r->unkE8 > 20.0f) {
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
            } else if (r->unkF0 > 1.5644444f) {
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
        count |= r->unk2BC >= 91;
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
        } else if (r->unkF0 > 1.5644444f) {
            if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                ParticleSpawnSurface(r, 2);
            }
            if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                ParticleSpawnSurface(r, 3);
            }
        }
    }
}
