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
 *   before `if (n < 2)`; D_80087338 is s8 (lb).
 * - Engine torque: the table interpolation times the gear ratio is computed
 *   before D_800881C0 = 0 and the 0x400 tests, then e *= 100/10 in place.
 * - RacerStartSpinOut(r, 1) and RacerWrapAngles(r) take the racer only (m2c's
 *   float arguments were leftover f12 values); func_8005D190 is the sqrtf
 *   fallback of the inline sqrt.s.
 * Left: scheduling/allocation throughout (load order in the weight-transfer
 *   and four-wheel load blocks, the 0.1815/-0.2541 steering clamp that
 *   retail cross-jumps after loading the limit into one register, the
 *   (s32)(float)body->unkE8 argument), the frame (retail 224 bytes,
 *   saving s0-s8 with &D_800881A4 hoisted into s8; here 208), and the per-section variable split
 *   is approximate.
 * 2026-10-22 (pass 33): 1,792/261 -> 654 raw / 140 masked.
 * - k and n are one int local except where both are live (surface index,
 *   loop counter, switch flags); r now gets s1 as in retail.
 * - Loop head: `t = r->unk20 * 0.8f * f54` after the angle copy, stored to
 *   unk114 after the table lookups (as 8002601C); unk28 cube as
 *   `b = x * x; b *= x;`.
 * - Gear interpolation: a short temp for c * 0.002f; the rpm delta reuses b;
 *   D_800881C0 = 0 before d; `d = interp; d *= ratio;`; else arm computes the
 *   interpolation into i before clearing flag 0x400; gear factor in b.
 * - D_8015E67C/80/84 are one Vec3f (in-struct: the vel -= stores now block
 *   the next load as in retail).
 * - Suspension: wheel[0] flags &= ~2 after the h2 dot product.
 * - D_800881A4 x/z update order picks retail's s8 vs absolute addressing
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
 * D_80087348/D_80087338 are const tables; 903FC.z sum computed into a temp
 * before the 881A4 updates, which use D_800881D8*D_8012C488*0.5f inline;
 * b2/d2/c2 row order; `D_80088178 = D_8008817C = ...` chain order (stops a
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
 * `q *= -0.91f; D_80103330 = q;`, surface indices through n, stepwise
 * surface==9 count, `count = r->flags & 0x30` before the wheel flags,
 * `j += D_800881E8` split, `wheel->len > params->f08/f14` operand order, the
 * spin-angle wrap/abs written into j, spin product through j, m2 * D_8012C488
 * into its own local (sc), axle 2.2f products in short locals with the
 * negation in q, vec scaling grouped before the 903FC.y update, p's clamp web
 * in c, grip squared through j, and `u *= c;` on the limit's line (retail has
 * no line break there). Left: global-alloc swaps among long-lived float
 * locals (d2, j, the -D_80096A3C CSE value, a2), the RacerMoveCollide/E04 result
 * copy (a1/a0 instead of v0), a jump-table kscore artifact.

 * Pass 36 (2026-10-24): 124 -> 71 raw, masked 3 -> 1 (the 1 is the switch
 * jump-table %lo that kscore cannot resolve). Retail-derived shapes: the
 * RacerMoveCollide/80010E04 result goes through its own int `res` (v0, no s0
 * copy); the spin-angle wrap is `b = b < 0 ? b + 360 : 360 - b` (all arms
 * into a temp); `i2 *= i2 * i2; i2 = 1 - i2;` in place; grip squared into
 * j; `if (D_800881C0 >= D_800881CC)` load order; the gear factor starts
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
 *   RandSigned call; D_80094B48 != 0 arm first with `a = -a` in the else;
 *   unk110 += x < 0 ? -x : x; count |= ... as separate statements; flag
 *   shift through k; wheel pointers set front then rear around the normal
 *   sums (retail keeps both stores); grip blend duplicated into both arms;
 *   unkE8 held in a local; D_8015E5BC = -D_800903B8/-D_80096A3C written next
 *   to its += ; rear-axle [2] term computed early into the reused variable.
 * - Left: r/k swap (retail k=s0, r=s1; r's global-alloc priority wins here),
 *   so most raw lines differ only in s0/s1; D_800881A4 base-register vs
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
 * - `D_800881BC = 0.0f;` sits with the D_800881A4 zeroing (store order).
 * - D_801021B4 is computed before D_801021B0 (exact.py; kscore masks it).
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
extern void func_80046AD4(Racer *, s32);
extern float sqrtf(float);

extern float D_8006D188;
extern float D_8006E650;
extern float gReciprocals[];
extern Mtx34 *gScratchMtx;
extern Mtx34 *gRacerMatrices;
extern Mtx34 *gRacerInvMtx;
extern Mtx34 **gRacerMtxPtrs;
extern Mtx34 **gRacerInvMtxPtrs;
extern s32 gObjFlagActive;
extern Vec3f D_80087290[];
extern const s8 D_80087338[];
extern const Vec3f D_80087348[];
extern s32 gBitCount2[];
extern float gGearTorqueScale[];
extern float gEngineTorqueCurve[];
extern float D_80087488[];
extern s32 gCrashImpactSounds[];
extern s32 D_800874F0;
extern s32 D_800874F4[];
extern float D_8008750C;
extern float D_80088168;
extern float D_80088170;
extern float D_80088174;
extern float D_80088178;
extern float D_8008817C;
extern float D_80088180;
extern float D_80088184;
extern float D_80088188;
extern float D_80088190;
extern float D_80088194;
extern float D_80088198;
extern float D_800881A0;
extern Vec3f D_800881A4;
extern Vec3f D_800881B0;
extern float D_800881BC;
extern float D_800881C0;
extern float D_800881C4;
extern float D_800881C8;
extern float D_800881CC;
extern float D_800881D0;
extern float D_800881D4;
extern float D_800881D8;
extern float D_800881DC;
extern float D_800881E0;
extern float D_800881E4;
extern float D_800881E8;
extern float D_800881EC;
extern float D_800903B8;
extern Vec3f D_800903FC;
extern Vec3f *gPathEdgeB;
extern s32 D_8009047C;
extern Wheel *gCurWheel;
extern s32 D_800928D4[3];
extern float D_80094964;
extern s32 D_80094B48;
extern Vec3f *gPathEdgeA;
extern Params *gCurRacerParams;
extern s32 gFrameParity;
extern float D_800959A4;
extern float D_80096328;
extern float D_80096A3C;
extern s32 D_80096A9C;
extern Vec3f D_80097090;
extern float D_8009709C;
extern float D_800970A0;
extern float D_800970D8;
extern float D_800970DC;
extern float D_8009712C;
extern Mtx34 *gCurRacerInvMtx;
extern Vec3f D_801000F0;
extern float D_80100108;
extern float D_80100120;
extern float D_801001F0;
extern Wheel *gCurWheelPair;
extern float D_80101D68;
extern float D_80101F80;
extern float D_801021B0;
extern float D_801021B4;
extern float D_80103330;
extern float D_8010336C;
extern Vec3f D_801033E4;
extern Mtx34 *gCurRacerMtx;
extern Track *gCurPath;
extern float D_80103BB4;
extern Vec3f D_80105D88;
extern s32 D_80105D94;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float D_80106004;
extern float D_80106724;
extern s32 D_8012C258;
extern s32 D_8012C2D8;
extern float D_8012C2DC;
extern float D_8012C488;
extern float D_8015E5BC;
extern float D_8015E5C4;
extern float D_8015E628;
extern Body *gCurRacerBody;
extern Vec3f D_8015E67C;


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
        D_800881EC = r->angle[1];
        tq = r->unk20 * 0.8f * gCurRacerParams->f54;
        D_80105D94 = gBitCount2[r->unkCC & 3];
        D_80096A9C = gBitCount2[(r->unkCC >> 2) & 3];
        D_8012C258 = D_80105D94 + D_80096A9C;
        D_8009047C = gBitCount2[r->unkC8 & 3];
        D_8012C2D8 = gBitCount2[(r->unkC8 >> 2) & 3];
        r->unk114 = tq;
        D_80094B48 = D_8009047C + D_8012C2D8;
        if (D_80094B48 != 0) {
            D_80101D68 = gReciprocals[D_80094B48];
            D_80106724 = gReciprocals[D_8009047C];
            D_800970D8 = gReciprocals[D_8012C2D8];
        } else {
            D_80101D68 = D_8008750C;
            D_80106724 = D_8008750C;
            D_800970D8 = D_8008750C;
        }
        if (r->unk28 >= 0.05f) {
            b = r->unk28 * r->unk28;
            b *= r->unk28;
            D_800881C8 = b * 5500.0f;
            D_800881CC = D_800881C8;
        } else {
            D_800881C8 = 0.0f;
            D_800881CC = 0.0f;
        }
        gCurWheel = &r->wheel[2];
        if (r->gear > 0) {
            D_800881C4 = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            D_800881C4 *= gCurRacerParams->gear[r->gear].ratio * r->unk2D4;
            if (D_800881C4 < 0.0f) {
                D_800881C4 = -D_800881C4;
            }
        } else if (r->gear == -1) {
            D_800881C4 = r->unkE8 * FloatRecipSafe(gCurWheel->f14) * 572.95776f;
            D_800881C4 *= gCurRacerParams->gear[1].ratio * -1.5f * r->unk2D4;
            if (D_800881C4 < 0.0f) {
                D_800881C4 = -D_800881C4;
            }
        } else {
            D_800881C4 = r->throttle * 8000.0f;
        }
        b = r->throttle * 8000.0f;
        r->unkD4 = r->unkD4 * 0.75f + D_800881C4 * 0.25f;
        D_800881C4 = r->unkD4;
        c = b - D_800881C4;
        if (r->gear == 1) {
            if ((D_800881C4 < 2500.0f) & (c > 0.0f)) {
                if (c < 2000.0f) {
                    c = b;
                } else {
                    c = D_800881C4 + 2000.0f;
                }
            } else if ((D_800881C4 < 4500.0f) & (c > 0.0f)) {
                if (D_800881C4 + c < 4500.0f) {
                    c = b;
                } else {
                    c = 4500.0f;
                }
            } else {
                c = D_800881C4;
            }
            if (c > 8000.0f) {
                c = 8000.0f;
            }
        } else {
            c = D_800881C4;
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
            if ((r->unkC8 & 0xC) && (b = D_800881C4 - b) > 0.0f) {
                D_800881C0 = 0.0f;
                c = D_80087488[k] * (1.0f - c) + D_80087488[k + 1] * c;
                c *= gCurRacerParams->gear[r->gear].ratio;
                if (D_80087488[k + 1] == 0.0f) {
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
                D_800881CC += c;
            } else {
                tq = gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c;
                r->flags &= ~0x400;
                D_800881BC = gCurRacerParams->f90 * tq;
                if (r->throttle < 0.05f) {
                    D_800881BC *= 0.0f;
                }
                b = gGearTorqueScale[r->gear] * gCurRacerParams->gear[r->gear].ratio;
                D_800881C0 = r->unk2D8 * D_800881BC * b;
                if (r->flags & 0x400000) {
                    D_800881C0 *= 1.33f;
                }
                if (r->flags & 0x2000) {
                    D_800881C4 = 750.0f;
                    r->rpm -= 1000.0f;
                }
                if (r->unk2C4 != 0) {
                    r->rpm += r->unk2C4 * 30;
                }
            }
        } else if (r->gear == -1) {
            D_800881BC = gCurRacerParams->f90 * (gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c);
            if (r->throttle < 0.05f) {
                D_800881BC = 0.0f;
            }
            D_800881C0 = r->unk2D8 * -1.5f * gCurRacerParams->gear[1].ratio * D_800881BC;
        } else {
            D_800881C0 = 0.0f;
        }
        if (gCurWheel->flags & 0x10) {
            if (D_8012C2D8 != 0) {
                D_800881C4 = 100.0f;
            } else {
                D_800881C4 = 200.0f;
            }
        } else if ((gCurWheel->flags & 0x20) && (gCurWheel->spin == 0.0f || D_8012C2D8 == 0)) {
            if (D_8012C2D8 != 0) {
                D_800881C4 = -100.0f;
            } else {
                D_800881C4 = -200.0f;
            }
        } else {
            if (D_800881C4 < 750.0f) {
                D_800881C4 = r->throttle * 8000.0f;
            }
            D_800881C4 = (D_800881C4 - r->rpm) * 0.125f;
        }
        r->rpm += D_800881C4;
        if (r->rpm > 8000.0f) {
            r->rpm = 8000.0f;
        } else if (r->rpm < D_8006D188) {
            r->rpm = D_8006D188;
        }
        if (r->flags & 0x10) {
            D_800881C0 = 0.0f;
        }
        D_800881E0 = r->unkE8 * 0.00175f * r->unkE8;
        if (r->unkE8 < 0.0f) {
            D_800881E0 = -D_800881E0;
        }
        if (r->unkC8 == 0) {
            D_800881E0 *= 0.5f;
        }
        D_800881E0 *= gCurRacerParams->f58;
        D_800881DC = r->unkEC * 0.00175f * r->unkEC;
        if (r->unkEC < 0.0f) {
            D_800881DC = -D_800881DC;
        }
        D_800881A0 = r->unk114 * 1.4629181e-9f;
        if (D_8009047C != 0 && D_8012C2D8 != 0 && D_800881A0 != 0.0f) {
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
            D_800881D0 = D_8008750C;
        }
        if (D_800881D8 > r->unkDC) {
            r->unkDC = r->unkDC * 0.9f + D_800881D8 * 0.1f;
        } else {
            r->unkDC = r->unkDC * 0.4f + D_800881D8 * 0.6f;
        }

        /* Steering load split. */
        if (__builtin_abs(gCurRacerBody->angle[0]) <= 0x3FFFFFFF) {
            j = gCurRacerBody->unkE0 * 0.75f;
            D_80100108 = AngleSinCosLerp(j, &D_801001F0);
            D_8015E5BC = -gCurRacerParams->f64 * 1.1f;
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
            b = j * (-gCurRacerParams->f64 * 3.0f * gCurRacerParams->f30 * D_801001F0);
            D_80088170 = (D_8015E5BC * (-gCurRacerParams->f38 * D_801001F0 - gCurRacerParams->f30 * D_80100108) - b) * gCurRacerParams->f40;
            D_80088174 = (D_8015E5BC * (gCurRacerParams->f34 * D_801001F0 + gCurRacerParams->f30 * D_80100108) + b) * gCurRacerParams->f40;
        } else {
            D_80088170 = D_80088174 = -gCurRacerParams->f64 * 1.1f * 0.5f;
        }
        if (__builtin_abs(gCurRacerBody->angle[2]) <= 0x3FFFFFFF) {
            D_801021B4 = -D_80088174 * 0.91f;
            D_801021B0 = -D_80088170 * 0.91f;
            j = gCurRacerBody->unkE8;
            D_80100108 = AngleSinCosLerp(j, &D_801001F0);
            o = D_801001F0 * 0.5f;
            c = gCurRacerParams->f30 * gCurRacerParams->f48 * D_80100108;
            b = r->unkDC * r->unk2DC * gCurRacerParams->f30 * D_801001F0 * D_801021B0 * gCurRacerParams->f48;
            D_80088178 = D_80088170 * (o + c) - b;
            D_8008817C = D_80088170 * (o - c) + b;
            c = gCurRacerParams->f30 * gCurRacerParams->f50 * D_80100108;
            b = r->unkDC * r->unk2DC * gCurRacerParams->f30 * D_801001F0 * D_801021B4 * gCurRacerParams->f50;
            D_80088180 = D_80088174 * (o + c) - b;
            D_80088184 = D_80088174 * (o - c) + b;
        } else {
            D_80088178 = D_8008817C = D_80096A3C * 0.5f;
            D_80088180 = D_80088184 = D_800903B8 * 0.5f;
        }

        /* Mean ground normal under the four wheels. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        D_801000F0.x = gCurWheel->normal[0] + gCurWheelPair->normal[0];
        D_801000F0.y = gCurWheel->normal[1] + gCurWheelPair->normal[1];
        D_801000F0.z = gCurWheel->normal[2] + gCurWheelPair->normal[2];
        gCurWheel = &r->wheel[2];
        gCurWheelPair = &r->wheel[3];
        D_801000F0.x += gCurWheel->normal[0] + gCurWheelPair->normal[0];
        D_801000F0.y += gCurWheel->normal[1] + gCurWheelPair->normal[1];
        D_801000F0.z += gCurWheel->normal[2] + gCurWheelPair->normal[2];
        D_801000F0.x *= 0.25f;
        D_801000F0.y *= 0.25f;
        D_801000F0.z *= 0.25f;
        D_80100108 = AngleSinCosLerp(gCurRacerBody->angle[1], &D_801001F0);
        D_800881B0.x = D_800881D8 * 0.599991f * D_801001F0;
        D_800881B0.y = 0.0f;
        D_800881B0.z = D_800881D8 * -0.599991f * D_80100108;
        q = D_800881B0.x * D_801000F0.x + D_801000F0.y * D_800881B0.y + D_800881B0.z * D_801000F0.z;
        if (q < 0.0f) {
            q *= -0.91f;
            D_80103330 = q;
            D_80088178 += q * D_80088178;
            D_8008817C += q * D_8008817C;
            D_80088180 += q * D_80088180;
            D_80088184 += q * D_80088184;
        } else {
            D_80103330 = 0.0f;
        }
        if (D_80088178 > 0.0f) {
            D_80088178 = 0.0f;
        }
        if (D_8008817C > 0.0f) {
            D_8008817C = 0.0f;
        }
        if (D_80088180 > 0.0f) {
            D_80088180 = 0.0f;
        }
        if (D_80088184 > 0.0f) {
            D_80088184 = 0.0f;
        }
        D_8015E5BC = -gCurRacerParams->f64 * 1.1f;
        D_80088170 = D_80088178 + D_8008817C;
        D_80088174 = D_80088180 + D_80088184;
        if (D_80088170 + D_80088174 < D_8015E5BC * 6.0f) {
            b = D_8015E5BC * 6.0f * FloatRecipSafe(D_80088170 + D_80088174);
            D_80088178 *= b;
            D_8008817C *= b;
            D_80088180 *= b;
            D_80088184 *= b;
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
        D_80096A3C = D_8015E5BC * 0.0f + (1.0f - b) * 0.5f * D_8015E5BC;
        D_800903B8 = D_8015E5BC - D_80096A3C;
        D_8015E5C4 = D_80096A3C * 0.5f;
        D_80103BB4 = D_8015E5C4;
        D_8010336C = D_800903B8 * 0.5f;
        D_8009709C = D_8010336C;
        D_8015E5C4 = r->unkB8 * 0.75f + D_8015E5C4 * 0.25f;
        D_80103BB4 = r->unkBC * 0.75f + D_80103BB4 * 0.25f;
        D_8010336C = r->unkC0 * 0.75f + D_8010336C * 0.25f;
        D_8009709C = r->unkC4 * 0.75f + D_8009709C * 0.25f;
        r->unkB8 = D_8015E5C4;
        r->unkBC = D_80103BB4;
        r->unkC0 = D_8010336C;
        r->unkC4 = D_8009709C;
        D_80100120 = -D_8015E5C4 * 0.91f;
        D_800959A4 = -D_80103BB4 * 0.91f;
        D_80096328 = -D_8010336C * 0.91f;
        D_80101F80 = -D_8009709C * 0.91f;
        D_801021B0 = D_80100120 + D_800959A4;
        D_801021B4 = D_80096328 + D_80101F80;
        D_8012C488 = D_801021B0 + D_801021B4;
        D_80096A3C = -D_801021B0 * 1.1f;
        D_800903B8 = -D_801021B4 * 1.1f;
        D_800970DC = FloatRecipSafe(D_8012C488);
        j = r->grip[0] * r->grip[0];
        D_800881D8 *= j * 0.75f + 0.25f;
        D_800881B0.x = D_800881D8 * D_801001F0;
        D_800881B0.y = 0.0f;
        D_800881B0.z = -D_800881D8 * D_80100108;
        D_800903FC.x = D_800881D8 * D_8012C488 * gCurRacerMtx->m[0][0];
        D_800903FC.y = 0.0f;
        D_800903FC.z = D_800881D8 * D_8012C488 * gCurRacerMtx->m[2][0];
        D_800903FC.x -= D_800881DC * gCurRacerMtx->m[0][0] + D_800881E0 * gCurRacerMtx->m[0][2];
        D_800903FC.z -= D_800881DC * gCurRacerMtx->m[2][0] + D_800881E0 * gCurRacerMtx->m[2][2];
        if (r->vel[1] < 0.0f) {
            if (r->unk104 >= 5) {
                if (r->vel[1] < -273.77777f) {
                    r->vel[1] = -273.77777f;
                }
            }
        }
        D_80105D88.x = 0.0f;
        D_80105D88.y = 0.0f;
        D_80105D88.z = 0.0f;
        D_800881E4 = 0.0f;
        if (D_800881E0 > 0.0f) {
            D_800881E4 += D_800881E0;
        }
        D_80088198 = 0.0f;
        D_800881E8 = 0.0f;

        /* Front axle. */
        gCurWheel = &r->wheel[0];
        gCurWheelPair = &r->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (D_8009047C != 0) {
            D_801033E4.x = 0.0f;
            D_801033E4.y = 0.0f;
            D_801033E4.z = 0.0f;
            D_80088190 = 0.0f;
            D_80088194 = 0.0f;
            D_80088168 = 0.0f;
            D_80094964 = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                D_801033E4.x += gCurWheel->normal[0];
                D_801033E4.y += gCurWheel->normal[1];
                D_801033E4.z += gCurWheel->normal[2];
                c = -gCurWheel->len * gCurRacerParams->f94;
                D_80088168 += D_80087290[n].z + gCurRacerParams->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + gCurRacerParams->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + gCurRacerParams->f5C * D_80087348[n].y;
                if (c > 0.0f) {
                    q = D_80088178 * gCurRacerInvMtx->m[1][1] + c;
                    D_80105D88.x += q * gCurRacerParams->f34;
                    D_80094964 += c;
                    D_80105D88.z -= q * 0.5f * gCurRacerParams->f44;
                } else {
                    q = D_80088178 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f18 * 1.1f;
                    D_80105D88.x += q * gCurRacerParams->f34;
                    D_80105D88.z -= q * gCurRacerParams->f44;
                }
            } else {
                fr1 = D_80088178 * 0.91f;
                D_800903FC.y += (fr1 - gCurRacerParams->f18) * 1.375f;
                q = (fr1 - 2.0f * gCurRacerParams->f18) * 1.375f;
                D_80105D88.x += q * gCurRacerParams->f34;
                D_80105D88.z -= q * gCurRacerParams->f44;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                D_801033E4.x += gCurWheelPair->normal[0];
                D_801033E4.y += gCurWheelPair->normal[1];
                D_801033E4.z += gCurWheelPair->normal[2];
                c = -gCurWheelPair->len * gCurRacerParams->f94;
                D_80088168 += D_80087290[n].z + gCurRacerParams->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + gCurRacerParams->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + gCurRacerParams->f5C * D_80087348[n].y;
                if (c > 0.0f) {
                    q = D_8008817C * gCurRacerInvMtx->m[1][1] + c;
                    D_80105D88.x += q * gCurRacerParams->f34;
                    D_80094964 += c;
                    D_80105D88.z += q * 0.5f * gCurRacerParams->f44;
                } else {
                    q = D_8008817C * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f18 * 1.1f;
                    D_80105D88.x += q * gCurRacerParams->f34;
                    D_80105D88.z += q * gCurRacerParams->f44;
                }
            } else {
                fr2 = D_8008817C * 0.91f;
                D_800903FC.y += (fr2 - gCurRacerParams->f18) * 1.375f;
                q = (fr2 - 2.0f * gCurRacerParams->f18) * 1.375f;
                D_80105D88.x += q * gCurRacerParams->f34;
                D_80105D88.z += q * gCurRacerParams->f44;
            }
            bscale = D_80106724;
            D_801033E4.x *= bscale;
            D_801033E4.y *= bscale;
            D_801033E4.z *= bscale;
            D_80088190 *= bscale;
            D_80088194 *= bscale;
            D_80088168 *= bscale;
            D_800903FC.y += D_80094964 * gCurRacerMtx->m[1][1];
            D_80100108 = AngleSinCosLerp(r->unk114, &D_801001F0);
            rx = r->unkEC + r->angvel[1] * gCurRacerParams->f34;
            w = r->unkE8;
            D_80097090.x = rx * D_801001F0 - w * D_80100108;
            D_80097090.z = rx * D_80100108 + w * D_801001F0;
            q = D_800881B0.x * D_801033E4.x + D_800881B0.z * D_801033E4.z;
            D_80094964 = -D_80096A3C + 2.0f * gCurRacerParams->f18 * 1.1f;
            if (q < 0.0f) {
                D_80094964 -= q * D_801021B0;
            }
            q = r->vel[0] * D_801033E4.x + r->vel[1] * D_801033E4.y + r->vel[2] * D_801033E4.z;
            if (q < 0.0f) {
                D_80094964 -= q * D_801021B0;
            }
            D_800881A4.x = 0.0f;
            D_800881A4.y = 0.0f;
            D_800881A4.z = 0.0f;
            D_800881BC = 0.0f;
            D_800903FC.y += (D_80088178 + D_8008817C) * D_801033E4.y;
            D_8015E5BC = -D_80096A3C;
            D_8015E5BC += D_8009047C * gCurRacerParams->f18 * 1.1f;
            j = D_8015E5BC * D_801033E4.x;
            w = D_8015E5BC * D_801033E4.z;
            b = j * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = j * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            w = j * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            rx = b * D_801001F0 - w * D_80100108;
            w = b * D_80100108 + w * D_801001F0;
            if (gCurWheel->spin != 0.0f) {
                b = rx * D_801001F0 + w * D_80100108;
            } else {
                b = 0.0f;
            }
            D_800903FC.x += b * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            dz3 = b * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            D_800881A4.z += w * D_801001F0 - rx * D_80100108;
            D_800881A4.x -= D_800881D8 * D_8012C488 * 0.5f * D_801001F0;
            D_800881A4.z += D_800881D8 * D_8012C488 * 0.5f * D_80100108;
            D_800903FC.z += dz3;
            if (r->grip[0] < 0.95f) {
                D_80088188 = r->grip[0] * 1.052f * (D_80088190 - D_80088194) + D_80088194;
            } else {
                D_80088188 = D_80088190;
            }
            rx = r->grip[0] * D_80097090.x * D_801021B0;
            D_80088198 += D_80088188;
            b = D_8015E5BC * D_80088188;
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
            D_800881A4.x -= b * D_801001F0;
            D_800881A4.z += b * D_80100108;
            w = D_80097090.z * D_801021B0;
            if (D_800881C8 > 0.0f) {
                w += D_800881A4.z;
            }
            if (gCurWheel->spin == 0.0f && D_800881C8 > 0.0f) {
                b = D_8015E5BC * D_80088188;
            } else {
                b = D_800881C8 * FloatRecipSafe(gCurWheel->f14) + D_8015E5BC * D_80088168;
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
            D_800881A4.x -= b * D_80100108;
            D_800881A4.z -= b * D_801001F0;
            rx = D_800881A4.x * 0.67f;
            rx *= rx;
            w = D_800881A4.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = D_80094964 * D_80088188 * boost;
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
                    if (D_800881A4.z < 0.0f) {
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
                if (D_800881A4.z < 0.0f) {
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
                D_800881A4.x *= c;
                D_800881A4.z *= c;
            }
            D_800881BC -= D_800881A4.z;
            if (D_800881BC < 0.0f) {
                D_800881BC = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->f1C * FloatRecipSafe(gCurWheel->f14) + D_800881BC;
                b = D_800881C8 * FloatRecipSafe(gCurWheel->f14);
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
                D_800881BC -= b;
            }
            j = D_800881BC * gCurWheel->f14 * gCurRacerParams->f20 * 0.5f;
            gCurWheel->spin += j * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            D_800903FC.x += D_800881A4.x * gCurRacerMtx->m[0][0] + D_800881A4.z * gCurRacerMtx->m[0][2];
            D_800903FC.y += D_800881A4.x * gCurRacerMtx->m[1][0] + D_800881A4.z * gCurRacerMtx->m[1][2];
            D_800903FC.z += D_800881A4.x * gCurRacerMtx->m[2][0] + D_800881A4.z * gCurRacerMtx->m[2][2];
            if (D_800881A4.z < 0.0f) {
                D_800881E4 -= D_800881A4.z;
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
            o2 = D_80088178 + D_8008817C - fr0;
            D_80094964 = fr0;
            D_800903FC.y += o2 * 1.25125f;
            if (D_80094B48 != 0) {
                D_80105D88.x += o2 * gCurRacerParams->f3C;
            } else {
                q = -fr0;
                D_80105D88.x += q * gCurRacerParams->f34;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            b = D_800881C8 * gCurRacerParams->f20 * 0.5f;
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
        if (D_8012C2D8 != 0) {
            D_801033E4.x = 0.0f;
            D_801033E4.y = 0.0f;
            D_801033E4.z = 0.0f;
            D_80088190 = 0.0f;
            D_80088194 = 0.0f;
            D_80088168 = 0.0f;
            D_80094964 = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                D_801033E4.x += gCurWheel->normal[0];
                D_801033E4.y += gCurWheel->normal[1];
                D_801033E4.z += gCurWheel->normal[2];
                c = -gCurWheel->len * gCurRacerParams->fA0;
                D_80088168 += D_80087290[n].z + gCurRacerParams->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + gCurRacerParams->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + gCurRacerParams->f5C * D_80087348[n].y;
                if (c > 0.0f) {
                    q = D_80088180 * gCurRacerInvMtx->m[1][1] + c;
                    D_80105D88.x += q * gCurRacerParams->f38;
                    D_80094964 += c;
                    D_80105D88.z -= q * 0.5f * gCurRacerParams->f4C;
                } else {
                    q = D_80088180 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f24 * 1.1f;
                    D_80105D88.x += q * gCurRacerParams->f38;
                    D_80105D88.z -= q * gCurRacerParams->f4C;
                }
            } else {
                fr4 = D_80088180 * 0.91f;
                D_800903FC.y += (fr4 - gCurRacerParams->f24) * 1.375f;
                q = (fr4 - 2.0f * gCurRacerParams->f24) * 1.375f;
                D_80105D88.x += q * gCurRacerParams->f38;
                D_80105D88.z -= q * gCurRacerParams->f4C;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                D_801033E4.x += gCurWheelPair->normal[0];
                D_801033E4.y += gCurWheelPair->normal[1];
                D_801033E4.z += gCurWheelPair->normal[2];
                c = -gCurWheelPair->len * gCurRacerParams->fA0;
                D_80088168 += D_80087290[n].z + gCurRacerParams->f5C * D_80087348[n].z;
                D_80088190 += D_80087290[n].x + gCurRacerParams->f5C * D_80087348[n].x;
                D_80088194 += D_80087290[n].y + gCurRacerParams->f5C * D_80087348[n].y;
                if (c > 0.0f) {
                    q = D_80088184 * gCurRacerInvMtx->m[1][1] + c;
                    D_80105D88.x += q * gCurRacerParams->f38;
                    D_80094964 += c;
                    D_80105D88.z += q * 0.5f * gCurRacerParams->f4C;
                } else {
                    q = D_80088184 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->f24 * 1.1f;
                    D_80105D88.x += q * gCurRacerParams->f38;
                    D_80105D88.z += q * gCurRacerParams->f4C;
                }
            } else {
                fr5 = D_80088184 * 0.91f;
                D_800903FC.y += (fr5 - gCurRacerParams->f24) * 1.375f;
                q = (fr5 - 2.0f * gCurRacerParams->f24) * 1.375f;
                D_80105D88.x += q * gCurRacerParams->f38;
                D_80105D88.z += q * gCurRacerParams->f4C;
            }
            spd = D_800970D8;
            D_801033E4.x *= spd;
            D_801033E4.y *= spd;
            D_801033E4.z *= spd;
            D_80088190 *= spd;
            D_80088194 *= spd;
            D_800903FC.y += D_80094964 * gCurRacerMtx->m[1][1];
            D_80097090.x = r->unkEC + r->angvel[1] * gCurRacerParams->f38;
            D_80097090.z = r->unkE8;
            q = D_800881B0.x * D_801033E4.x + D_800881B0.z * D_801033E4.z;
            D_80088168 *= spd;
            D_80094964 = -D_800903B8 + 2.0f * gCurRacerParams->f24 * 1.1f;
            if (q < 0.0f) {
                D_80094964 -= q * D_801021B4;
            }
            q = r->vel[0] * D_801033E4.x + r->vel[1] * D_801033E4.y + r->vel[2] * D_801033E4.z;
            if (q < 0.0f) {
                D_80094964 -= q * D_801021B4;
            }
            D_800881A4.x = 0.0f;
            D_800881A4.y = 0.0f;
            D_800881A4.z = 0.0f;
            D_800881BC = 0.0f;
            if (r->grip[1] < 0.95f) {
                D_80088188 = r->grip[1] * 1.052f * (D_80088190 - D_80088194) + D_80088194;
            } else {
                D_80088188 = D_80088190;
            }
            D_800903FC.y += (D_80088180 + D_80088184) * D_801033E4.y;
            D_8015E5BC = -D_800903B8;
            D_8015E5BC += D_8012C2D8 * gCurRacerParams->f24 * 1.1f;
            b = D_8015E5BC * D_801033E4.x;
            w = D_8015E5BC * D_801033E4.z;
            rx = b * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = b * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            D_80088198 += D_80088188;
            w = b * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            if (gCurWheel->spin == 0.0f) {
                rx = 0.0f;
            }
            D_800903FC.x += rx * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            D_800903FC.z += rx * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            D_800881A4.z += w;
            b = D_800881C0 * FloatRecipSafe(gCurWheel->f14);
            D_800881A4.z += b;
            rx = r->grip[1] * D_80097090.x * D_801021B4;
            D_800881BC += b;
            b = D_8015E5BC * D_80088188;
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
            g2 = D_80097090.z * D_801021B4;
            D_800881A4.x -= b;
            if (D_800881CC > 0.0f) {
                g2 += D_800881A4.z;
            }
            if (gCurWheel->spin == 0.0f && D_800881CC > 0.0f) {
                b = D_8015E5BC * D_80088188;
            } else {
                b = D_800881CC * FloatRecipSafe(gCurWheel->f14) + D_8015E5BC * D_80088168;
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
            D_800881A4.z -= b;
            D_800881A4.x -= D_800881D8 * D_8012C488 * 0.5f;
            rx = D_800881A4.x * 0.67f;
            rx *= rx;
            w = D_800881A4.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = D_80094964 * D_80088188 * boost;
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
                    if (D_800881A4.z < 0.0f) {
                        gCurWheel->flags |= 0x20;
                        gCurWheelPair->flags |= 0x20;
                    }
                    if (w * 1.5f <= rx) {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                    } else if (rx * 1.5f <= w) {
                        if (D_800881A4.z > 0.0f) {
                            gCurWheel->flags |= 0x18;
                            gCurWheelPair->flags |= 0x18;
                        } else {
                            gCurWheel->flags |= 8;
                            gCurWheelPair->flags |= 8;
                        }
                    } else {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                        if (D_800881A4.z > 0.0f) {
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
                if (D_800881A4.z < 0.0f) {
                    gCurWheel->flags |= 0x20;
                    gCurWheelPair->flags |= 0x20;
                }
                if (w * 1.5f <= rx) {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                } else if (rx * 1.5f <= w) {
                    if (D_800881A4.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                } else {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                    if (D_800881A4.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                }
                D_800881A4.x *= c;
                D_800881A4.z *= c;
            }
            D_800881BC -= D_800881A4.z;
            if (D_800881BC < 0.0f) {
                D_800881BC = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                g2 = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->f28 * FloatRecipSafe(gCurWheel->f14) + D_800881BC;
                b = D_800881CC * FloatRecipSafe(gCurWheel->f14);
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
                D_800881BC -= b;
            }
            b = D_800881BC * gCurWheel->f14 * gCurRacerParams->f2C * 0.5f;
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            if (((gCurWheel->flags >> 4) & 1) & (b > 0.0f)) {
                if (r->gear > 0) {
                    c = 572.95776f;
                    c *= gCurRacerParams->gear[r->gear].ratio * r->unk2D4;
                    D_800881C4 = D_80097090.z * FloatRecipSafe(gCurWheel->f14) * c;
                    if (D_800881C4 >= 4500.0f) {
                        gCurWheel->flags &= ~0x18;
                        gCurWheelPair->flags &= ~0x18;
                    }
                }
            }
            D_800903FC.x += D_800881A4.x * gCurRacerMtx->m[0][0] + D_800881A4.z * gCurRacerMtx->m[0][2];
            D_800903FC.y += D_800881A4.x * gCurRacerMtx->m[1][0] + D_800881A4.z * gCurRacerMtx->m[1][2];
            D_800903FC.z += D_800881A4.x * gCurRacerMtx->m[2][0] + D_800881A4.z * gCurRacerMtx->m[2][2];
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
            a3 = D_80088180 + D_80088184 - ax2;
            D_80094964 = ax2;
            D_800903FC.y += a3 * 1.25125f;
            if (D_80094B48 != 0) {
                D_80105D88.x -= a3 * gCurRacerParams->f3C;
            } else {
                q = -ax2;
                D_80105D88.x += q * gCurRacerParams->f38;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            if (D_800881C0 >= D_800881CC) {
                if (D_800881C0 > 0.0f) {
                    gCurWheel->flags |= 0x10;
                    gCurWheelPair->flags |= 0x10;
                }
                b = (D_800881C0 - D_800881CC) * gCurRacerParams->f2C * 0.5f;
            } else {
                gCurWheel->flags |= 0x20;
                gCurWheelPair->flags |= 0x20;
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
                b = (D_800881CC - D_800881C0) * gCurRacerParams->f2C * 0.5f;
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
        if (D_8009047C != 0 && D_8012C2D8 != 0 && !(r->flags & 0x10)) {
            D_80088198 *= 0.5f;
            r->angvel[1] *= 1.0f - D_80088198 * 0.08f;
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
        if (D_80094B48 != 0) {
            if ((r->flags & 2) && D_8009047C != 0) {
                D_80100108 = AngleSinCosLerp(r->unk114, &D_801001F0);
                D_801033E4.x = gCurRacerMtx->m[0][0] * D_801001F0 - gCurRacerMtx->m[0][2] * D_80100108;
                D_801033E4.y = gCurRacerMtx->m[1][0] * D_801001F0 - gCurRacerMtx->m[1][2] * D_80100108;
                D_801033E4.z = gCurRacerMtx->m[2][0] * D_801001F0 - gCurRacerMtx->m[2][2] * D_80100108;
                if (r->unkC8 & 1) {
                    gCurWheel = &r->wheel[0];
                    j = gCurWheel->normal[0] * D_801033E4.x + gCurWheel->normal[1] * D_801033E4.y + gCurWheel->normal[2] * D_801033E4.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    D_8006E650 += j * 1.4142271f;
                }
                if (r->unkC8 & 2) {
                    gCurWheel = &r->wheel[1];
                    j = gCurWheel->normal[0] * D_801033E4.x + gCurWheel->normal[1] * D_801033E4.y + gCurWheel->normal[2] * D_801033E4.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    D_8006E650 += j * 1.4142271f;
                }
            }
            if (D_80094B48 < 3) {
                j = D_801000F0.x * gCurRacerInvMtx->m[0][0] + D_801000F0.y * gCurRacerInvMtx->m[0][1] + D_801000F0.z * gCurRacerInvMtx->m[0][2];
                q = D_801000F0.x * gCurRacerInvMtx->m[1][0] + D_801000F0.y * gCurRacerInvMtx->m[1][1] + D_801000F0.z * gCurRacerInvMtx->m[1][2];
                w = D_801000F0.x * gCurRacerInvMtx->m[2][0] + D_801000F0.y * gCurRacerInvMtx->m[2][1] + D_801000F0.z * gCurRacerInvMtx->m[2][2];
                j = AngleSinLerp(AngleAtan2Lerp(j, q));
                c = AngleSinLerp(AngleAtan2Lerp(w, q));
                q = (gCurRacerParams->f64 + gCurRacerParams->f18 + gCurRacerParams->f24) * 0.66f;
                if (j > 0.0f) {
                    if (!(r->unkC8 & 5) && D_80105D88.z <= 0.0f) {
                        D_80105D88.z += j * q * 0.5f * (gCurRacerParams->f44 + gCurRacerParams->f4C);
                    }
                } else if (j < 0.0f && !(r->unkC8 & 0xA) && D_80105D88.z >= 0.0f) {
                    D_80105D88.z += j * q * 0.5f * (gCurRacerParams->f44 + gCurRacerParams->f4C);
                }
                if (c > 0.0f) {
                    if (!(r->unkC8 & 3) && D_80105D88.x >= 0.0f) {
                        D_80105D88.x -= c * q * gCurRacerParams->f3C;
                    }
                } else if (c < 0.0f && !(r->unkC8 & 0xC) && D_80105D88.x <= 0.0f) {
                    D_80105D88.x -= c * q * gCurRacerParams->f3C;
                }
            }
        } else {
            if ((r->angvel[0] < 0.0f) == (D_80105D88.x < 0.0f)) {
                D_80105D88.x *= 0.5f;
            } else if (r->angvel[0] > 0.0f) {
                j = gCurRacerParams->f68 * -0.05f * r->angvel[0];
                if (j < D_80105D88.x) {
                    D_80105D88.x = j;
                }
            }
            if ((r->angvel[2] < 0.0f) == (D_80105D88.z < 0.0f)) {
                D_80105D88.z *= 0.25f;
            } else {
                j = gCurRacerParams->f78 * -0.2f * r->angvel[2];
                tq = j;
                if (tq < 0.0f) {
                    tq = -tq;
                }
                if (D_80105D88.z < 0.0f ? -D_80105D88.z < tq : D_80105D88.z < tq) {
                    D_80105D88.z = j;
                }
            }
        }

        /* Boost push. */
        if (r->flags & 0x1000) {
            if (D_8012C2D8 != 0) {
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
                sc = b * D_8012C488;
                D_800903FC.x += sc * gCurRacerMtx->m[0][2];
                D_800903FC.y += sc * gCurRacerMtx->m[1][2];
                D_800903FC.z += sc * gCurRacerMtx->m[2][2];
            }
            r->flags &= 0xFEFFEFFF;
        }

        /* Integrate. */
        D_800881A4.x = D_800903FC.x * gCurRacerInvMtx->m[0][0] + D_800903FC.y * gCurRacerInvMtx->m[0][1] + D_800903FC.z * gCurRacerInvMtx->m[0][2];
        D_800881A4.y = D_800903FC.x * gCurRacerInvMtx->m[1][0] + D_800903FC.y * gCurRacerInvMtx->m[1][1] + D_800903FC.z * gCurRacerInvMtx->m[1][2];
        D_800881E8 *= D_800970DC;
        D_800881A4.z = D_800903FC.x * gCurRacerInvMtx->m[2][0] + D_800903FC.y * gCurRacerInvMtx->m[2][1] + D_800903FC.z * gCurRacerInvMtx->m[2][2];
        if ((D_800881A4.x < 0.0f) == (r->unkEC < 0.0f)) {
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
            D_800881A4.x *= -c;
            D_800903FC.x = D_800881A4.x * gCurRacerMtx->m[0][0] + D_800881A4.y * gCurRacerMtx->m[0][1] + D_800881A4.z * gCurRacerMtx->m[0][2];
            D_800903FC.y = D_800881A4.x * gCurRacerMtx->m[1][0] + D_800881A4.y * gCurRacerMtx->m[1][1] + D_800881A4.z * gCurRacerMtx->m[1][2];
            D_800903FC.z = D_800881A4.x * gCurRacerMtx->m[2][0] + D_800881A4.y * gCurRacerMtx->m[2][1] + D_800881A4.z * gCurRacerMtx->m[2][2];
        }
        r->accel[0] = D_800903FC.x * D_800970DC;
        r->accel[1] = D_800903FC.y * D_800970DC;
        r->accel[2] = D_800903FC.z * D_800970DC;
        r->vel[0] += gPhysicsStep * r->accel[0];
        r->vel[1] += gPhysicsStep * r->accel[1];
        r->vel[2] += gPhysicsStep * r->accel[2];
        r->angaccel[0] = D_80105D88.x * gCurRacerParams->f6C;
        r->angaccel[1] = D_80105D88.y * gCurRacerParams->f74;
        r->angaccel[2] = D_80105D88.z * gCurRacerParams->gear[0].ratio;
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
        if (D_80094B48 != 0) {
            if (D_8009047C != 0 && D_8012C2D8 != 0) {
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
        D_800881A4.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * D_800881A4.y;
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
        D_800881A4.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * D_800881A4.y;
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
        D_800881A4.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * D_800881A4.y;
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
        D_800881A4.y = D_80094964 - gCurWheel->f18;
        gCurWheel->f18 = D_80094964;
        if (gCurWheel->f18 > 0.0f) {
            gCurWheel->f18 *= gCurRacerParams->f98;
        } else {
            gCurWheel->f18 *= gCurRacerParams->f9C;
        }
        if (gCurWheel->len <= gCurRacerParams->f04) {
            D_80094964 = 0.0f;
        }
        gCurWheel->len += gPhysicsStep * 0.25f * D_800881A4.y;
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
            D_800928D4[0] = AngleAtan2Lerp(b * 0.5f, gCurPath->height[r->unk40] - gCurPath->height[r->unk3C]);
            D_800928D4[1] = gCurRacerBody->angle[1];
            D_800928D4[2] = 0;
            MtxEuler(D_800928D4, gScratchMtx);
            e2 = r->unk2E4 * r->unkF0 * func_8001A1DC(r);
            D_8015E67C.x = e2 * gScratchMtx->m[0][2];
            D_8015E67C.y = e2 * gScratchMtx->m[1][2];
            D_800970A0 = e2;
            D_8015E67C.z = e2 * gScratchMtx->m[2][2];
        } else {
            D_8015E67C.x = 0.0f;
            D_8015E67C.y = 0.0f;
            D_8015E67C.z = 0.0f;
            D_800970A0 = 0.0f;
        }
        r->vel[0] += D_8015E67C.x;
        r->vel[1] += D_8015E67C.y;
        r->vel[2] += D_8015E67C.z;
        if (!(count & 1)) {
            res = RacerMoveCollide(r);
        } else {
            res = RacerMoveCollideGround(r);
        }
        if (res != 0) {
            UpdateOrientation(r);
        }
        r->vel[0] -= D_8015E67C.x;
        r->vel[1] -= D_8015E67C.y;
        r->vel[2] -= D_8015E67C.z;

        /* Spin-out tracking. */
        if (r->flags & 0x10) {
            D_800881EC = r->angle[1] - D_800881EC;
            if (D_800881EC < 0.0f && D_800881EC < -2.1474836e9f) {
                D_800881EC += 4294967296.0f;
            }
            if (D_800881EC > 0.0f && D_800881EC > 2.1474836e9f) {
                D_800881EC -= 4294967296.0f;
            }
            D_800881EC *= 8.381903e-8f;
            r->unk110 += D_800881EC < 0.0f ? -D_800881EC : D_800881EC;
            if ((gFrameParity != 0) & (count == 1)) {
                D_800881EC = 360.0f - r->unk110;
                while (D_800881EC > 360.0f) {
                    D_800881EC -= 360.0f;
                }
                b = RacerTrackHeadingDiff(r);
                if ((r->angvel[1] < 0.0f) != (b < 0.0f)) {
                    b = b < 0.0f ? b + 360.0f : 360.0f - b;
                } else {
                    b = b < 0.0f ? -b : b;
                }
                r->unk110 += D_800881EC - b;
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
        D_80106004 = 0.0f;
        D_8012C2DC = 0.0f;
        D_8015E628 = 0.0f;
        D_8009712C = 0.0f;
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
                D_80106004 = -b;
                b = D_80106004 * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                D_80106004 -= b * gCurRacerMtx->m[1][1];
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
                D_8012C2DC = -j;
                j = D_8012C2DC * 0.33f * c;
                if (gCurWheel->len - j < gCurRacerParams->f04) {
                    j = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= j;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                D_8012C2DC -= j * gCurRacerMtx->m[1][1];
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
                D_8015E628 = -b;
                b = D_8015E628 * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                D_8015E628 -= b * gCurRacerMtx->m[1][1];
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
                D_8009712C = -b;
                b = D_8009712C * 0.33f * c;
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                D_8009712C -= b * gCurRacerMtx->m[1][1];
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
            if (D_80087338[gCurWheel->surface] & 2) {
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
                SoundPlayAtRacer(D_800874F0, r, 0xFF);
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
                    func_80046AD4(r, n);
                    k2 = gCrashImpactSounds[k];
                }
                SoundPlayAtRacer(k2, r, 0xFF);
                j = D_801000F0.y * 0.8f + (1.0f - D_801000F0.y);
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
                    SoundPlayAtRacer(D_800874F4[RandUpToA(2)], r, 0xFF);
                }
            }
            if ((r->unkC8 == 5) | (r->unkC8 == 0xA) || (r->unkC8 == 3) | (r->unkC8 == 0xC)) {
                r->unkD0++;
            } else {
                if (r->unk104 == 0 && r->unkD0 >= 5 && (r->flags & 2)) {
                    SoundPlayAtRacer(D_800874F4[RandUpToA(2)], r, 0xFF);
                }
                r->unkD0 = 0;
            }
            r->unk104 = 0;
            gCurWheel = &r->wheel[0];
            gCurWheelPair = &r->wheel[1];
            D_801000F0.x = gCurWheel->normal[0] + gCurWheelPair->normal[0];
            D_801000F0.y = gCurWheel->normal[1] + gCurWheelPair->normal[1];
            D_801000F0.z = gCurWheel->normal[2] + gCurWheelPair->normal[2];
            gCurWheel = &r->wheel[2];
            gCurWheelPair = &r->wheel[3];
            D_801000F0.x += gCurWheel->normal[0] + gCurWheelPair->normal[0];
            D_801000F0.y += gCurWheel->normal[1] + gCurWheelPair->normal[1];
            D_801000F0.z += gCurWheel->normal[2] + gCurWheelPair->normal[2];
            D_801000F0.x *= 0.25f;
            D_801000F0.y *= 0.25f;
            D_801000F0.z *= 0.25f;
            k = 0;
            if (D_80106004 > 0.0f) {
                k = 1;
            }
            if (D_8012C2DC > 0.0f) {
                k |= 2;
            }
            if (D_8015E628 > 0.0f) {
                k |= 4;
            }
            if (D_8009712C > 0.0f) {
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
                q = (D_80106004 + D_8012C2DC + D_8015E628 + D_8009712C) * 0.25f;
                r->pos[0] += q * D_801000F0.x;
                r->pos[1] += q * D_801000F0.y;
                r->pos[2] += q * D_801000F0.z;
                D_80106004 -= q;
                D_8012C2DC -= q;
                D_8015E628 -= q;
                D_8009712C -= q;
                j = ((D_8012C2DC + D_80106004) * FloatRecipSafe(gCurRacerBody->frontZ) + (D_8009712C + D_8015E628) * FloatRecipSafe(gCurRacerBody->rearZ)) * 0.5f;
                c = ((D_8012C2DC - D_80106004) * FloatRecipSafe(r->wheel[0].x) + (D_8009712C - D_8015E628) * FloatRecipSafe(r->wheel[2].x)) * 0.5f;
                break;
            case 3:
                q = (D_8012C2DC + D_80106004) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[0];
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                gCurWheel = &r->wheel[1];
                D_80106004 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->len - b < gCurRacerParams->f04) {
                    b = gCurWheel->len - gCurRacerParams->f04;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f00 - gCurWheel->len;
                D_8012C2DC -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->rearZ);
                r->pos[0] -= q * D_801000F0.x;
                r->pos[1] -= q * D_801000F0.y;
                r->pos[2] -= q * D_801000F0.z;
                j = (D_8012C2DC + D_80106004) * FloatRecipSafe(gCurRacerBody->frontZ) * 0.5f;
                c = (D_8012C2DC - D_80106004) * FloatRecipSafe(r->wheel[0].x);
                break;
            case 12:
                q = (D_8009712C + D_8015E628) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &r->wheel[2];
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                gCurWheel = &r->wheel[3];
                D_80106004 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->len - b < gCurRacerParams->f10) {
                    b = gCurWheel->len - gCurRacerParams->f10;
                }
                gCurWheel->len -= b;
                gCurWheel->y = gCurRacerParams->f0C - gCurWheel->len;
                D_8009712C -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->frontZ);
                r->pos[0] += q * D_801000F0.x;
                r->pos[1] += q * D_801000F0.y;
                r->pos[2] += q * D_801000F0.z;
                j = (D_8009712C + D_8015E628) * FloatRecipSafe(gCurRacerBody->rearZ) * 0.5f;
                c = (D_8009712C - D_8015E628) * FloatRecipSafe(r->wheel[2].x);
                break;
            case 5:
                q = (D_80106004 + D_8015E628) * 0.5f * FloatRecipSafe(r->wheel[3].x);
                r->pos[0] -= q * D_801000F0.x;
                r->pos[1] -= q * D_801000F0.y;
                r->pos[2] -= q * D_801000F0.z;
                j = D_80106004 * FloatRecipSafe(gCurRacerBody->frontZ) + D_8015E628 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(D_80106004 * FloatRecipSafe(r->wheel[0].x) + D_8015E628 * FloatRecipSafe(r->wheel[2].x)) * 0.5f;
                break;
            case 10:
                q = (D_8012C2DC + D_8009712C) * 0.5f * FloatRecipSafe(r->wheel[2].x);
                r->pos[0] += q * D_801000F0.x;
                r->pos[1] += q * D_801000F0.y;
                r->pos[2] += q * D_801000F0.z;
                j = D_8012C2DC * FloatRecipSafe(gCurRacerBody->frontZ) + D_8009712C * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(D_8012C2DC * FloatRecipSafe(r->wheel[1].x) + D_8009712C * FloatRecipSafe(r->wheel[3].x)) * 0.5f;
                break;
            case 1:
                j = D_80106004 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -D_80106004 * FloatRecipSafe(r->wheel[0].x);
                break;
            case 2:
                j = D_8012C2DC * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -D_8012C2DC * FloatRecipSafe(r->wheel[1].x);
                break;
            case 4:
                j = D_8015E628 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -D_8015E628 * FloatRecipSafe(r->wheel[2].x);
                break;
            case 8:
                j = D_8009712C * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -D_8009712C * FloatRecipSafe(r->wheel[3].x);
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
        D_80100108 = AngleSinCos(r->unkF8 - gCurRacerBody->angle[1], &D_801001F0);
        lat = r->unkEC * D_80100108 + r->unkE8 * D_801001F0;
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
            if (D_80100108 < 0.0f) {
                D_80103330 -= D_80100108;
            } else {
                D_80103330 += D_80100108;
            }
        }
        if (D_80103330 > 1.0f) {
            D_80103330 = 1.0f;
        }
        r->unkE4 = r->unkE4 * 0.67f + D_80103330 * 0.33f;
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
            count |= D_80105D94 == 0 && D_8009047C != 0;
            if (count != 0) {
                ParticleSpawnSurface(r, 0);
                ParticleSpawnSurface(r, 1);
            } else if (r->unkF0 > 1.5644444f) {
                if (D_80087338[gCurWheel->surface] != 0) {
                    ParticleSpawnSurface(r, 0);
                }
                if (D_80087338[gCurWheelPair->surface] != 0) {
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
        count |= D_80096A9C == 0 && D_8012C2D8 != 0;
        if (count != 0) {
            ParticleSpawnSurface(r, 2);
            ParticleSpawnSurface(r, 3);
        } else if (r->unkF0 > 1.5644444f) {
            if (D_80087338[gCurWheel->surface] != 0) {
                ParticleSpawnSurface(r, 2);
            }
            if (D_80087338[gCurWheelPair->surface] != 0) {
                ParticleSpawnSurface(r, 3);
            }
        }
    }
}
