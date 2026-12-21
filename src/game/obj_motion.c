/* Object motion tasks: flying, spinning, drifting, path following
 * (0x800288B0-0x8002AB20).
 * One retail object: a pad word follows it. */
/* module: 0x800288B0 0x8002AB20 */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_types.h"
#include "offroad_collision.h"
#include "offroad_track.h"

extern void ObjFreeAndExit(SceneObject *);
extern s32 RaceAnyPlayerPast(s32);
extern s32 CameraProgressDelta(s32);
extern void TaskExit(void);
extern void ObjAwaitApproach(ObjApproachCtx *, SceneObject *);
extern s32 gObjPathGroundNormal;
extern float gStraightFlipShift;
extern float RandSigned(void);
extern float RandAbs(void);
extern s32 RandRange(s32);
extern u8 gSpinChildTemplate[];
extern s32 gObjSheetImageBases[2];
extern s32 gObjDriftSpeed;
extern void ObjDrift(SceneObject *, ObjDriftCtx *, s32, float, float, float);
extern s32 *gTwoPointPathNodes;
extern s32 gPathObjStarted;
extern s32 gPathObjKnocked;
extern float gKnockedObjVel, gKnockedObjVelY, gKnockedObjVelZ;
extern float FloatRecipSafe(float);
extern void ObjTumbleTask(void);
extern u8 gLaunchedPieceTemplate[];
extern void ObjDropTask(void);

/* Fly-off thread for an object: pushes it away along its heading, then each
   frame advances it by the frame time and, once past 35200 units, banks and
   rolls it toward the limits with branch-free steps. The roll steps assign
   `roll` in each arm and finish with `roll += cur` (GCC cross-jumps the
   shared tail), the yaw step keeps its compare in `t` so fold cannot turn
   `-t & k` back into a branch, and the late arms subtract a `turn`
   variable (subu) rather than a literal. */

/* Thread for an object launched past the camera: places it 12800 units
   back along its heading, waits for gRaceStarted, plays sound 84, then flies
   it 195.56 units per tick (distance in ctx->dist), banking and
   turning by 0xB60B61 per tick once past 35200 (bank in ctx->bank,
   direction by gTrack), until 80000, then hands it to ObjFreeAndExit. */
void ObjFlyBankTask(void)
{
    ObjFlyBankCtx *ctx = TASK_CTX(ObjFlyBankCtx);
    SceneObject *obj;
    float yawCos;
    float yawSin;
    float step;
    float d;
    s32 k;
    s32 bank;
    s32 roll;
    s32 turn;
    s32 cur;
    s32 yaw;
    s32 t;

    ctx->bank = 0;
    ctx->dist = 0;
    obj = ctx->obj;
    obj->pos.z -= (float)gTrackStartCamPos[1] - gCamera->eye.z;
    yawSin = AngleSinCosLerp(obj->angle[1], &yawCos);
    d = yawSin * 12800.0f;
    obj->pos.x -= d;
    yawCos *= 12800.0f;
    obj->pos.z -= yawCos;
    obj->flags &= ~0x11;
    do {
        TaskWait(0, 1);
    } while (gRaceStarted == 0);
    SoundPlayScaled(84, 224, 1.0f);
    goto start;
fly: /* goto-entered loop */
    TaskWait(0, 1);
start:
    if ((float)ctx->dist >= 80000.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 195.559998f;
    d = (float)ctx->dist + step;
    bank = ctx->bank;
    k = gFrameTicks - 1;
    ctx->dist = (s32)d;
    if (!(d < 35200.0f)) {
    turning:
        roll = 0;
        cur = obj->angle[2];
        if (bank <= 0x4000001A) {
            yaw = obj->angle[0];
            turn = 0xB60B61;
            if (gTrack == 4) {
                turn = -0xB60B61;
                roll = -(cur > (s32)0xD5555544) & turn;
                roll += cur;
            } else {
                if (cur <= 0x2AAAAABB) {
                    roll = 0xB60B61;
                }
                roll += cur;
            }
            bank += 0xB60B61;
            turn += obj->angle[1];
            t = yaw <= 0x11C71C78;
            obj->angle[0] = (-t & 0xB60B61) + yaw;
            obj->angle[1] = turn;
        } else {
            turn = 0xB60B61;
            if (gTrack == 4) {
                if (cur < 0) {
                    roll = cur + turn;
                }
            } else if (cur > 0) {
                roll = cur - turn;
            }
        }
        obj->angle[2] = roll;
        if (--k >= 0) {
            goto turning; /* a do-while changes the block layout */
        }
        ctx->bank = bank;
    }
    MtxEuler(obj->angle, gScratchMtx->m);
    obj->pos.x += gScratchMtx->m[0][2] * step;
    obj->pos.y += gScratchMtx->m[1][2] * step;
    obj->pos.z += gScratchMtx->m[2][2] * step;
    goto fly;
}

/* Thread for a flying object (ctx->obj): waits until RaceAnyPlayerPast
   accepts its progress minus 28800, then each frame advances 109.51 units
   per tick along its matrix's third column (distance in ctx->dist),
   spinning angle[2] once past 11520 and starting sound 87 (handle in
   ctx->sound) once CameraProgressDelta reports 20800 or less. Hands the
   object to ObjFreeAndExit after 51200. */
void ObjFlySpinTask(void)
{
    ObjFlySpinCtx *ctx = TASK_CTX(ObjFlySpinCtx);
    SceneObject *obj = ctx->obj;
    float step;
    float dist;
    s32 k;
    s32 n;

    ctx->dist = 0;
    obj->angle[0] = 0x01C71C72;
    obj->flags &= ~0x11;
wait:
    TaskWait(0, 1);
    if (!RaceAnyPlayerPast((s32)((float)obj->progress - 28800.0f))) {
        goto wait; /* a do-while schedules the wait differently */
    }
    ctx->sound = 0;
fly:
    TaskWait(0, 1);
    if ((float)ctx->dist >= 51200.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 109.51f;
    dist = (float)ctx->dist + step;
    ctx->dist = (s32)dist;
    n = obj->angle[2];
    if (!(dist < 11520.0f)) {
        for (k = 0; k < gFrameTicks; k++) {
            n += 0x02222223;
        }
        obj->angle[2] = n;
    }
    n = CameraProgressDelta(obj->progress);
    if (ctx->sound == 0 && !((float)n > 20800.0f)) {
        ctx->sound = SoundPlayInOwnSlot(87);
    }
    MtxEuler(obj->angle, gScratchMtx->m);
    obj->pos.x += gScratchMtx->m[0][2] * step;
    obj->pos.y += gScratchMtx->m[1][2] * step;
    obj->pos.z += gScratchMtx->m[2][2] * step;
    goto fly; /* as a C loop, loop weighting reallocates the registers */
}

/* Wait until the object is flagged and within range, release it, then play its sound. */
void ObjAwaitApproach(ObjApproachCtx *context, SceneObject *object)
{
    AnimState *owner;
    s32 distance;
    do {
        TaskWait(0, 1);
        if (!(object->flags & gObjFlagActive)) continue;
        distance = CameraProgressDelta(object->progress);
        if (context->range >= distance) break;
    } while (1);
    owner = AnimFind(object);
    object->flags &= ~gObjFlagHasTask;
    if (owner) owner->timer &= 0x7FFFFFFF;
    if (context->sound) SoundPlayScaled(context->sound, context->volume, 1.0f);
    object->task = 0;
    TaskExit();
}

/* Approach-sound task for the task's object: ObjAwaitApproach with range
   12800, sound 255 at volume 255. */
void ObjApproachSound255Task(void)
{
    ObjApproachCtx *context = TASK_CTX(ObjApproachCtx);
    SceneObject *object = context->obj;
    context->range = 12800;
    context->sound = 255;
    context->volume = 255;
    ObjAwaitApproach(context, object);
}

/* Approach-sound task for the task's object: ObjAwaitApproach with range
   12800, sound 93 at volume 255. */
void ObjApproachSound93Task(void)
{
    ObjApproachCtx *context = TASK_CTX(ObjApproachCtx);
    SceneObject *object = context->obj;
    context->range = 12800;
    context->sound = 93;
    context->volume = 255;
    ObjAwaitApproach(context, object);
}

/* Approach task for the task's object: ObjAwaitApproach with range 6400
   and no sound. */
void ObjApproachSilentTask(void)
{
    ObjApproachCtx *context = TASK_CTX(ObjApproachCtx);
    SceneObject *object = context->obj;
    context->range = 6400;
    context->sound = 0;
    ObjAwaitApproach(context, object);
}

/* Callback wrapper (address stored as data) around TaskExit. */
void ObjExitImmediatelyTask(void)
{
    TaskExit();
}

/* Retail'yawSin variable reuse: `off` also holds the yawSin*speed product and `old`
   holds the initial cell and the tag built from it. The off test shares the
   flag'yawSin source line (with -g a .line switch between them moves the
   assembler'yawSin hazard nop past the join label), and the tag'yawSin final shift and
   or are one statement, which keeps counts[old]++ in retail'yawSin registers. */

/* Thread moving `obj` straight along its heading (angle[1]) at `ctx->speed`
   per tick: waits until RaceAnyPlayerPast accepts obj->progress minus the
   start distance, then each frame moves it, keeps its cell counts in
   gSectionObjCounts and its ground slot (slot, previous in prevSlot) up to date, and hands
   it to ObjFreeAndExit after 11520 units. */
void ObjMoveStraight(SceneObject *obj, ObjMoveCtx *ctx)
{
    float yawCos;
    float yawSin;
    float dt;
    float y;
    float off;
    s32 *counts;
    u32 hi;
    AnimState *link;
    s32 slot;
    s32 old;

    yawSin = AngleSinCosLerp(obj->angle[1], &yawCos);
    off = yawSin * (float)ctx->speed;
    ctx->vx = off;
    yawCos = yawCos * (float)ctx->speed;
    counts = gSectionObjCounts;
    ctx->groundHit = 0;
    ctx->groundKey = -1;
    ctx->vz = yawCos;
    hi = obj->tag >> 16;
    old = hi & 0xFF;
    ctx->cell = old;
    hi &= 0xFF00;
    do {
        TaskWait(0, 1);
    } while (!RaceAnyPlayerPast(obj->progress - ctx->distance));
    ctx->distance = 0;
    link = AnimFind(obj);
    if (link != 0) {
        link->timer &= 0x7FFFFFFF;
    }
move:
    TaskWait(0, 1);
    if ((float)ctx->distance >= 11520.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    dt = (float)gFrameTicks;
    ctx->distance = (float)ctx->distance + dt * (float)ctx->speed;
    obj->pos.x += dt * (float)ctx->vx;
    obj->pos.z += dt * (float)ctx->vz;
    counts[ctx->cell]--;
    y = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjPathGroundNormal, (TrackItem **)&ctx->groundHit, &ctx->groundKey); /* groundHit is a word field here */
    off = (y == 1.17549421e-38f) ? 1.0f : 0.0f; if (off == 0.0f) {
        slot = ObjFindTaggedInList((TrackItem *)ctx->groundHit, gCollHitCellIndex, ctx->cell, obj->slot); /* groundHit is a word field in this context */
        if (obj->slot < 0) {
            if (obj->slot != slot) {
                obj->prevSlot = obj->slot;
            }
        }
        obj->slot = slot;
    }
    old = ctx->cell;
    counts[old]++;
    old |= hi;
    old = (old << 16) | 0x8000;
    obj->tag = old;
    goto move; /* as a C loop, loop weighting reallocates the registers */
}

/* Straight-mover task: start distance 22400 + random 0..4800; half the time (fresh
   random seed from the clock) move the object gStraightFlipShift along its heading
   and turn it round; speed 23.5 +- 25%, then ObjMoveStraight. */
void ObjMoveStraightFlipTask(void)
{
    ObjMoveCtx *context = TASK_CTX(ObjMoveCtx);
    SceneObject *object = context->obj;
    float yawCos;
    float x;

    context->distance = (s32)((float)RandRange(0x12C0) + 22400.0f);
    RandSetIndex(TimeGetLow32());
    if (!(RandAbs() < 0.5f)) {
        float z;

        x = object->pos.x + gStraightFlipShift * AngleSinCosLerp(object->angle[1], &yawCos);
        z = object->pos.z + gStraightFlipShift * yawCos;

        object->angle[1] -= 0x80000000;
        object->pos.x = x;
        yawCos = z;
        object->pos.z = z;
    }
    x = RandSigned() * 0.25f + 1.0f;
    x *= 23.5f;
    context->speed = (s32)x;
    ObjMoveStraight(object, context);
}

/* Straight-mover task: start distance 32000 + random 0..2400, speed 22 +- 10%,
   then ObjMoveStraight. */
void ObjMoveStraightTask(void)
{
    ObjMoveCtx *context = TASK_CTX(ObjMoveCtx);
    SceneObject *object = context->obj;

    context->distance = (s32)((float)RandRange(0x960) + 32000.0f);
    context->speed = (s32)((RandSigned() * 0.1f + 1.0f) * 22.0f);
    ObjMoveStraight(object, context);
}

/* Object-thread task that cycles four states (two timed spins, a rise and
 * a fall with a spawned child that follows it) (752 bytes). Matching notes:
 * - The child position uses `AngleSinCos(yaw, &c)` (sine returned, cosine
 *   through c). The first read of c goes into x, which is then reassigned
 *   (`x = c; x *= K; x += ...`): CSE drops the c equivalence when x changes,
 *   so `c *= -20.761f` reloads c from the stack as retail does.
 * - `f = obj->pos.z - f; f += c;` reuses f (global pseudo): the subtraction
 *   then cannot tie to the loaded pos.z temp and lands in f's f10.
 */

void ObjSpinWithChildTask(void)
{
    ObjSpinChildCtx *ctx = TASK_CTX(ObjSpinChildCtx);
    SceneObject *obj = ctx->obj;
    s32 state;
    s32 timer;
    s32 step;
    float f;
    float c;
    float x;
    SceneObject *child;
    SceneObject *n;
    s32 yaw;

    obj->flags = (obj->flags & ~1) | 0x10;
    ctx->timer = 0;
    ctx->child = 0;
    state = 3;
    ctx->state = state;
    obj->angle[1] += 0xBE93E93E;
loop: /* goto loop: retail block order (the add block follows it) */
    TaskWait(0, 1);
    timer = ctx->timer;
    if (timer > 0) {
        timer -= gFrameTicks;
        f = gFrameTicks;
        ctx->timer = timer;
    } else {
        state++;
        state &= 3;
        ctx->state = state;
        switch (state) {
        case 0:
            n = ObjAlloc((u32 *)gSpinChildTemplate); /* the template words */
            if (n != 0) {
                ctx->child = n;
                n->slot = obj->slot;
                n->progress = obj->progress;
                n->tag = obj->tag;
                n->paletteTable = gObjSheetPaletteTables[1];
                n->paletteBase = gObjSheetPaletteBases[1];
                n->imageBase = gObjSheetImageBases[1];
                n->flags = 0x800;
                n->angle[0] = 0;
                n->angle[2] = 0;
                ObjAdd(n);
            }
            timer += 30;
            ctx->height = -2372;
            ctx->timer = timer;
            break;
        case 1:
            timer += 60;
            ctx->timer = timer;
            break;
        case 2:
            timer += 30;
            ctx->timer = timer;
            break;
        default:
            n = ctx->child;
            timer += 60;
            ctx->timer = timer;
            if (n != 0) {
                ctx->child = 0;
                ObjFree(n);
            }
            break;
        }
        f = gFrameTicks;
    }
    f *= -36586760.0f;
    step = f;
    if (state & 1) {
        if (state == 3) {
            goto add; /* retail places this block after the loop */
        }
        step = obj->angle[1] - step;
        obj->angle[1] = step;
    } else {
        f = 76.5333328f;
        c = ctx->height;
        if (state != 0) {
            f = -76.5333328f;
        }
        c = c + f;
        ctx->height = c;
    }
    f = ctx->height + 2168.0f;
    child = ctx->child;
    if (child == 0) {
        goto loop;
    }
    f += obj->pos.y;
    child->pos.y = f;
    yaw = obj->angle[1];
    child->angle[1] = yaw;
    f = AngleSinCos(yaw, &c);
    x = c;
    x *= 1474.29602f;
    x += obj->pos.x;
    x += f * -20.7609997f;
    child->pos.x = x;
    f *= 1474.29602f;
    c *= -20.7609997f;
    f = obj->pos.z - f;
    f += c;
    child->pos.z = f;
    goto loop;
add:
    step += obj->angle[1];
    obj->angle[1] = step;
    goto loop;
}

/* Pick this round's object drift speed: 96 * (1 +- 0.33 random), then exit. */
void ObjPickDriftSpeedTask(void)
{
    gObjDriftSpeed = (s32)((RandSigned() * 0.33f + 1.0f) * 96.0f);
    TaskExit();
}

/* Scheduler task: waits until RaceAnyPlayerPast(object->progress - lead * 32)
   succeeds, then each frame moves the object by the context velocity until
   the 40000 countdown (decreasing by elapsed * rate) runs out, and releases
   it. The main loop is a goto loop: as a C loop, GCC's loop-weighted
   reference counts give object and context the opposite s-registers. */
void ObjDrift(SceneObject *object, ObjDriftCtx *context, s32 lead, float unusedVx, float unusedVz, float rate)
{
    s32 elapsed;
    float step;
    float next;
    s32 left;

    context->offset = lead << 5;
    context->timer = 40000;
    do {
        TaskWait(0, 1);
    } while (RaceAnyPlayerPast(object->progress - context->offset) == 0);
loop:
    TaskWait(0, 1);
    elapsed = gFrameTicks;
    step = elapsed;
    step *= rate;
    left = context->timer;
    next = left;
    next -= step;
    if (left >= 0) {
        context->timer = (s32)next;
        step = elapsed;
        next = object->pos.x + step * (float)context->vx;
        object->pos.x = next;
        next = object->pos.y + step * (float)context->vy;
        object->pos.y = next;
        next = object->pos.z + step * (float)context->vz;
        object->pos.z = next;
        goto loop;
    }
    ObjFreeAndExit(object);
}

/* Drift task: velocity gObjDriftSpeed along the object's heading into the task's
   vx/vz (vy zero), then ObjDrift for 1600 ticks. */
void ObjDriftForwardTask(void)
{
    float yawCos;
    float vx;
    float vz;
    float scale;
    ObjDriftCtx *context = TASK_CTX(ObjDriftCtx);
    SceneObject *object = context->obj;

    scale = (float)gObjDriftSpeed;
    vx = AngleSinCosLerp(object->angle[1], &yawCos) * scale;
    vz = yawCos * scale;
    context->vy = 0;
    context->vx = (s32)vx;
    context->vz = (s32)vz;
    yawCos = vz;
    ObjDrift(object, context, 0x640, vx, vz, scale);
}

/* Drift task for the task's object: velocity gObjDriftSpeed along the
   object's facing (third matrix column) into the task's vx/vy, then ObjDrift for 600
   ticks. Retail stores the y term and then (y term * column z) over vy, and
   passes an uninitialised float. */
void ObjDriftAlongMtxTask(void)
{
    ObjDriftCtx *context = TASK_CTX(ObjDriftCtx);
    SceneObject *object = context->obj;
    float scale = (float)gObjDriftSpeed;
    float unset; /* passed uninitialised, as in the retail code */
    float component;

    MtxEuler(object->angle, gScratchMtx->m);
    component = scale * gScratchMtx->m[0][2];
    context->vx = (s32)component;
    component = scale * gScratchMtx->m[1][2];
    context->vy = (s32)component;
    component = component * gScratchMtx->m[2][2];
    context->vy = (s32)component;
    ObjDrift(object, context, 600, component, unset, scale);
}

/* ObjFollowPathTwoPointTask: two-point path follower task (2,620 bytes), byte-exact.
 * Source-shape notes (all forced by retail's instructions):
 * - ctx position words are `*(float *)&ctx[i]` (CF): a cast deref is not an
 *   in-struct access, so sched keeps the address-taken `f` stores ordered
 *   against them as retail does.
 * - Values retail loads straight into a variable's register are written as
 *   `s = CF(9); s = s - x;`, `c = front[1].z; c = c - z;`, `k = CF(9);
 *   k = k + CF(12);`, `t = obj->pos.y; t = t + f;`.
 * - Retail loads gCollHitCellIndex (a1) between the collision test's compare and
 *   branch, and truncates step (a0) before the timer test, so both are read
 *   into ints (`m`, `j`) ahead of their branches; `j += obj->progress` sums in
 *   j's register.
 * - The prologue's step * cos product is its own float `w` (retail f2,
 *   used for f, fz and rz); the run-path dot products are split per line
 *   (retail's -g nops) with the f and CF(11) stores ahead of the node loads.
 * - The fall block's 0.1 and 35791396 constants sit in block-local
 *   variables (retail f20/f22).
 * - wait/run/done are goto loops and exits: a for (;;) wait loop lets
 *   loop.c see it and about 600 words change. The task words stay raw
 *   (no task type yet; the float words need the CF cast form above). */

/* Two-point path follower: the front and rear points of the object each
   walk the shared path (front node pointer `front`, rear `rear`); the object
   sits midway between them, faces from rear to front and is pitched by the
   height difference. Until gPathObjStarted is set it only tracks its start
   nodes; when gPathObjKnocked is set it is thrown off with a random spin. */
#define CF(i) (*(float *)&ctx[i])

void ObjFollowPathTwoPointTask(void)
{
    s32 *ctx;
    SceneObject *obj;
    TrackObjPoint *rear;
    TrackObjPoint *front;
    s32 last;
    s32 n;
    s32 m;
    s32 j;
    float f;
    float s;
    float k;
    float step;
    float inv;
    float seg;
    float t;
    float d;
    float c;
    float w;

    ctx = TASK_CTX(s32);
    rear = (TrackObjPoint *)gTwoPointPathNodes;
    obj = ((SceneObject *)ctx[5]);
    gPathObjStarted = 0;
    gPathObjKnocked = 0;
    ctx[7] = 0;
    ctx[8] = 0;
    ctx[19] = 0;
    ctx[20] = 0;
    ctx[23] = 0;
    ctx[21] = -1;
    ctx[22] = -1;
    last = *(s32 *)rear - 1; /* point count */
    n = (obj->tag >> 16) & 0xFF;
    ctx[6] = n;
    ctx[17] = n;
    ctx[18] = n;
    ctx[15] = obj->angle[1];
    ctx[16] = obj->angle[1];
    s = AngleSinCosLerp(obj->angle[1], &f);
    step = obj->model->max.z;
    c = f;
    k = s * step;
    k = k + obj->pos.x;
    CF(9) = k;
    k = obj->pos.y;
    CF(10) = k;
    CF(13) = k;
    w = step * c;
    f = w;
    f = obj->pos.z + f;
    CF(11) = f;
    s = s * step;
    s = obj->pos.x - s;
    CF(12) = s;
    c = obj->pos.z - w;
    CF(14) = c;
    rear = (TrackObjPoint *)((s32 *)rear + 1); /* the list starts with a count word */
    front = rear;
wait:
    TaskWait(0, 1);
    n = gPathObjStarted;
    if (n != 0) {
        goto run;
    }
    n = RaceAnyPlayerPast((float)obj->progress - 51200.0f);
    gPathObjStarted = n;
    if (n != 0) {
        goto run;
    }
    f = front[1].z;
    k = front[1].x;
    k = k - front->x;
    f = f - front->z;
    s = CF(9);
    s = s - front->x;
    s *= k;
    c = CF(11);
    c = c - front->z;
    c *= f;
    t = c + s;
    if (!(t < 0.0f)) {
        front++;
        ctx[7]++;
    }
    f = rear[1].z;
    k = rear[1].x;
    k = k - rear->x;
    f = f - rear->z;
    s = CF(9);
    s = s - rear->x;
    s *= k;
    c = CF(11);
    c = c - rear->z;
    c *= f;
    t = c + s;
    if (!(t < 0.0f)) {
        rear++;
        ctx[8]++;
    }
    goto wait;
run:
    TaskWait(0, 1);
    if (!(ctx[7] < last)) {
        goto done;
    }
    if (gPathObjKnocked != 0) {
        float tenth;
        float big;

        ctx[3] = (ctx[3] & ~0x200) | 0x400;
        tenth = 0.1f;
        k = RandSigned() * tenth;
        t = k;
        k = k + 0.9f;
        s = gKnockedObjVel * k;
        f = 0.7f - t;
        CF(6) = s;
        f = gKnockedObjVelY * f;
        CF(7) = f;
        k = k * gKnockedObjVelZ;
        CF(8) = k;
        t = gFrameTicks;
        s = s * t;
        k = k * t;
        f = t * f;
        s = s + obj->pos.x;
        t = obj->pos.y;
        t = t + f;
        k = k + obj->pos.z;
        obj->pos.x = s;
        f = t;
        obj->pos.z = k;
        obj->pos.y = t;
        CF(9) = RandSigned() * 11930465.0f;
        big = 35791396.0f;
        CF(10) = RandSigned() * big * tenth;
        CF(11) = RandSigned() * tenth * big + big;
        t = gFrameTicks;
        k = k * t;
        n = k;
        obj->angle[2] += n;
        ctx[12] = 750;
        ctx[13] = 255;
        TaskRestart((OffroadSchedulerItem *)ctx, ObjTumbleTask);
        TaskWait(0, 1);
        return;
    }
    f = 158.4f;
    if (gLinkSession != 0) {
        f = 164.2f;
    }
    seg = front[1].dist;
    seg -= front->dist;
    step = gFrameTicks;
    step = step * f;
    inv = FloatRecipSafe(seg);
    k = AngleSinCosLerp(ctx[15], &f);
    f = step * f;
    k = k * step;
    k = k + CF(9);
    CF(9) = k;
    f = CF(11) + f;
    CF(11) = f;
    s = front[1].x;
    s = s - front->x;
    c = front[1].z;
    c = c - front->z;
    k = k - front->x;
    s *= k;
    f = f - front->z;
    c *= f;
    t = c + s;
    t = t * inv;
    t = t - seg;
    if (!(t < 0.0f)) {
        inv = t;
        ctx[7]++;
        front++;
        if (!(ctx[7] < last)) {
done:
            ObjFreeAndExit(obj);
            return;
        }
        s = front[1].x;
        t = front[1].z;
        d = AngleAtan2Lerp(s - front->x, t - front->z);
        ctx[15] = d;
        k = AngleSinCosLerp(ctx[15], &f) * inv;
        f = inv * f;
        k = k + front->x;
        CF(9) = k;
        f = front->z + f;
        CF(11) = f;
        seg = front[1].dist;
        s = FloatRecipSafe(seg - front->dist);
        t = inv;
        inv = s;
    }
    k = front[1].y;
    k = k - front->y;
    t = t * inv;
    k = k * t;
    k = k + front->y;
    k = k - obj->model->min.y;
    CF(10) = k;
    s = CF(9);
    c = CF(11);
    t = CollGroundHeightSkip(s, c, &ctx[17], &gObjPathGroundNormal, (TrackItem **)&ctx[19], &ctx[21]);
    m = gCollHitCellIndex;
    if (t != 1.1754942e-38f) {
        obj->progress = ((TrackItem *)ctx[19])->progress;
        obj->slot = ObjFindTaggedInList(((TrackItem *)ctx[19]), m, ctx[17], obj->slot);
    } else {
        obj->slot = 0;
        obj->progress += (s32)step;
    }
    seg = rear[1].dist;
    seg -= rear->dist;
    inv = FloatRecipSafe(seg);
    k = AngleSinCosLerp(ctx[16], &f);
    f = step * f;
    k = k * step;
    k = k + CF(12);
    CF(12) = k;
    f = CF(14) + f;
    CF(14) = f;
    s = rear[1].x;
    s = s - rear->x;
    c = rear[1].z;
    c = c - rear->z;
    k = k - rear->x;
    s *= k;
    f = f - rear->z;
    c *= f;
    t = c + s;
    t = t * inv;
    t = t - seg;
    if (!(t < 0.0f)) {
        inv = t;
        rear++;
        ctx[8]++;
        s = rear[1].x;
        t = rear[1].z;
        d = AngleAtan2Lerp(s - rear->x, t - rear->z);
        ctx[16] = d;
        k = AngleSinCosLerp(ctx[16], &f) * inv;
        f = inv * f;
        k = k + rear->x;
        CF(12) = k;
        f = rear->z + f;
        CF(14) = f;
        seg = rear[1].dist;
        s = FloatRecipSafe(seg - rear->dist);
        t = inv;
        inv = s;
    }
    k = rear[1].y;
    k = k - rear->y;
    t = t * inv;
    k = k * t;
    k = k + rear->y;
    k = k - obj->model->min.y;
    CF(13) = k;
    s = CF(12);
    c = CF(14);
    t = CollGroundHeightSkip(s, c, &ctx[18], &gObjPathGroundNormal, (TrackItem **)&ctx[20], &ctx[22]);
    m = gCollHitCellIndex;
    if (t != 1.1754942e-38f) {
        obj->progress = ((TrackItem *)ctx[20])->progress;
        obj->prevSlot = ObjFindTaggedInList(((TrackItem *)ctx[20]), m, ctx[18], obj->prevSlot);
        ctx[23] = 0;
    } else {
        j = step;
        n = ctx[23];
        n += gFrameTicks;
        ctx[23] = n;
        if (n >= 13) {
            obj->prevSlot = 0;
        }
        j += obj->progress;
        obj->progress = j;
    }
    k = CF(9);
    k = k + CF(12);
    k = k * 0.5f;
    obj->pos.x = k;
    k = CF(10);
    k = k + CF(13);
    k = k * 0.5f;
    obj->pos.y = k;
    k = CF(11);
    k = k + CF(14);
    k = k * 0.5f;
    obj->pos.z = k;
    s = CF(9);
    c = CF(11);
    d = AngleAtan2Lerp(s - CF(12), c - CF(14));
    obj->angle[1] = d;
    s = CF(10);
    d = AngleAtan2Lerp(s - CF(13), obj->model->max.z + obj->model->max.z);
    obj->angle[0] = d;
    gSectionObjCounts[ctx[6]]--;
    n = TrackObjSectionAt(obj, ctx[6]);
    ctx[6] = n;
    gSectionObjCounts[n]++;
    obj->tag = (obj->tag & 0xFF00FFFF) | (n << 16);
    goto run;
}

/* Place the context object at a fixed position and clear its active flags. */
void ObjPlaceFixedTask(void)
{
    SceneObject *object = TASK_CTX(SceneTask)->obj;

    object->pos.x = -37815.85f;
    object->pos.y = -53810.06f;
    object->pos.z = 249865.19f;
    object->task = 0;
    object->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Allocate an object, copy position and fields from the current context's
   object, count it in gSectionObjCounts[slot] and attach a ObjDropTask task. */
SceneObject *ObjSpawnDropAtCurrent(void *model, s32 slot)
{
    SceneObject *object = ObjAlloc(model);
    SceneObject *source = TASK_CTX(SceneTask)->obj;
    SceneTask *task;

    if (object != 0) {
        if (model == gLaunchedPieceTemplate) {
            object->alpha = 0x60000290;
        }
        object->pos.x = source->pos.x;
        object->pos.y = source->pos.y;
        object->pos.z = source->pos.z;
        object->slot = source->slot;
        object->prevSlot = source->prevSlot;
        object->progress = source->progress;
        object->tag = source->tag;
        object->angle[2] = 0;
        object->angle[1] = 0;
        object->angle[0] = 0;
        object->paletteTable = gParticlePaletteTable;
        object->paletteBase = gParticlePaletteBase;
        object->imageBase = gParticleImageBase;
        object->flags |= 0x01001000;
        ObjAdd(object);
        gSectionObjCounts[slot]++;
        task = TaskCreate(ObjDropTask, 0x2800);
        if (task != 0) {
            object->task = task;
            object->flags |= gObjFlagHasTask;
            task->obj = object;
            task->vel[0] = 0;
            task->vel[1] = 0;
            task->vel[2] = 0;
        }
    }
    return object;
}

/* Like ObjSpawnDropAtCurrent, but copying from an explicit source object. */
SceneObject *ObjSpawnDropAt(void *model, s32 slot, SceneObject *source)
{
    SceneObject *object = ObjAlloc(model);
    SceneTask *task;

    if (object != 0) {
        object->tag = source->tag;
        object->angle[2] = 0;
        object->angle[1] = 0;
        object->angle[0] = 0;
        object->pos.x = source->pos.x;
        object->pos.y = source->pos.y;
        object->pos.z = source->pos.z;
        object->slot = source->slot;
        object->progress = source->progress;
        object->paletteTable = gFxSheetData;
        object->paletteBase = gFxPaletteBase;
        object->imageBase = gFxImageBase;
        object->flags |= 0x01001000;
        ObjAdd(object);
        gSectionObjCounts[slot]++;
        task = TaskCreate(ObjDropTask, 0x2800);
        if (task != 0) {
            object->task = task;
            object->flags |= gObjFlagHasTask;
            task->obj = object;
            task->vel[0] = 0;
            task->vel[1] = 0;
            task->vel[2] = 0;
        }
    }
    return object;
}

/* Point-list mover (268 bytes). Matching notes:
 * - The time loop is a do-while entered by goto (retail j + bgezl; a while
 *   loop's exit test would be duplicated by jump.c).
 * - The time scale goes through dx (`dx = context->timer; rate *= dx;`) and the
 *   list base through point (`point = &context->points->x; ... point = point + index`): both
 *   variables are set more than once, so sched1 does not give their loads
 *   the birthing-insn maximum priority, and they stay at the top of the
 *   block as in retail.
 * - `index *= 12` (a byte offset added to the u32 base) puts the offset in
 *   index's register (a1).
 * - Each difference loads the current point into its own variable first
 *   (`dx = *point; dx = *nextPoint++ - dx;`); reassigning it makes CSE forget the load,
 *   so the sums reload point[-1], point[0], point[1] as retail does. Only one increment
 *   per pointer (nextPoint inside the first difference, then point).
 * - The z product and sum reuse rate (retail mul.s f8,f8,f2 into rate's
 *   register; `dz *= rate` gives the operands the other way round). */

/* Advance along the point list in context->points (count in ->count, current
   index in ->idx, time in ->timer) and place the context object between
   points index and index + 1. Returns how far past the last segment it is. */
s32 ObjFollowPoints(s32 period, float rate)
{
    ObjPointPathCtx *context = TASK_CTX(ObjPointPathCtx);
    s32 time;
    s32 index;
    float *point;
    float *nextPoint;
    float dx;
    float dy;
    float dz;
    SceneObject *obj;
    s32 over;

    time = context->timer + gFrameTicks;
    context->timer = time;
    index = context->idx;
    goto next;
    do {
        context->timer = time;
        index++;
    next:;
    } while ((time -= period) >= 0);
    if (index > context->count - 2) {
        index = context->count - 2;
    }
    context->idx = index;
    point = &context->points->x;
    dx = context->timer;
    rate *= dx;
    index *= 12;
    nextPoint = (float *)((u32)point + index);
    nextPoint += 3;
    point = (float *)((u32)point + index);
    dx = *point;
    dx = *nextPoint++ - dx;
    point++;
    dx *= rate;
    dy = point[0];
    dy = nextPoint[0] - dy;
    dy *= rate;
    dz = point[1];
    dz = nextPoint[1] - dz;
    rate *= dz;
    dx += point[-1];
    dy += point[0];
    rate += point[1];
    obj = context->obj;
    obj->pos.x = dx;
    obj->pos.y = dy;
    obj->pos.z = rate;
    over = context->idx - context->count + 2;
    return over < 0 ? 0 : over;
}

/* Keyframe interpolation (852 bytes): position and wrapped rotation of the
 * context object between keys frame and frame + 1. Matching notes:
 * - Timer loop: do-while entered by goto (retail j + bgezl).
 * - As in 8002A67C: the time scale goes through dx (`dx = ctx->timer;
 *   scale *= dx;`) and the key base through key (`key = ctx->keys; ... key = key +
 *   frame`), so sched1 does not hoist their loads as birthing insns;
 *   `frame *= 24` is a byte offset (frame's own register).
 * - Each difference loads the current key first (`dx = *key; dx = *nextKey++ -
 *   dx;`), so the sums reload the keys as retail does.
 * - dx/dy/dz are reused for the angle differences, and the angles are
 *   scaled to binary angle units in place (`dx *= 11930465.0f`).
 * - The flag negations go through scale (dead by then): `scale = -dx; if
 *   (flags & 1) dx = scale;` gives retail's neg.s before the branch and
 *   mov.s in it, and its f8.
 * - The third angle is wrapped using the second angle's test, as in retail.
 * - The angle wraps are goto loops: as C loops (while, or for with break)
 *   GCC's loop notes let jump.c copy the exit tests (11 words more). */

/* Advance the current keyframe animation by the frame time and write the
   interpolated position and rotation (degrees) to the object. Returns how
   many frames past the last usable key the animation is (0 while running).
   The third angle is wrapped using the second angle's test, as in retail. */
s32 ObjFollowKeyframes(s32 period, float scale, s32 flags)
{
    ObjKeyCtx *ctx;
    SceneObject *obj;
    s32 time;
    s32 frame;
    float *key;
    float *nextKey;
    float dx;
    float dy;
    float dz;
    s32 n;

    ctx = TASK_CTX(ObjKeyCtx);
    frame = ctx->frame;
    time = ctx->timer + gFrameTicks;
    ctx->timer = time;
    goto next;
    do {
        ctx->timer = time;
        frame++;
    next:;
    } while ((time -= period) >= 0);
    if (frame > ctx->count - 2) {
        frame = ctx->count - 2;
    }
    ctx->frame = frame;
    key = ctx->keys;
    dx = ctx->timer;
    scale *= dx;
    frame *= 24;
    nextKey = (float *)((u8 *)key + frame);
    nextKey += 6;
    key = (float *)((u8 *)key + frame);
    obj = ctx->obj;
    dx = *key;
    dx = *nextKey++ - dx;
    key++;
    dx *= scale;
    dy = *key++;
    dy = *nextKey++ - dy;
    dy *= scale;
    dz = *key;
    dz = *nextKey++ - dz;
    dz *= scale;
    dx += key[-2];
    dy += key[-1];
    obj->pos.x = dx;
    key++;
    dx = *key;
    dx = *nextKey++ - dx;
    dz += key[-1];
    obj->pos.y = dy;
    obj->pos.z = dz;
    if (dx < 0.0f) {
        goto rx_neg;
    }
rx_pos:
    if (dx <= 180.0f) {
        goto rx_done;
    }
    dx -= 360.0f;
    goto rx_pos;
rx_neg:
    if (dx >= -180.0f) {
        goto rx_done;
    }
    dx += 360.0f;
    goto rx_neg;
rx_done:
    key++;
    dy = *key;
    dy = *nextKey++ - dy;
    if (dy < 0.0f) {
        goto ry_neg;
    }
ry_pos:
    if (dy <= 180.0f) {
        goto ry_done;
    }
    dy -= 360.0f;
    goto ry_pos;
ry_neg:
    if (dy >= -180.0f) {
        goto ry_done;
    }
    dy += 360.0f;
    goto ry_neg;
ry_done:
    dz = key[1];
    dz = *nextKey - dz;
    if (dz < 0.0f) {
        goto rz_neg;
    }
rz_pos:
    if (dy <= 180.0f) {
        goto rz_done;
    }
    dy -= 360.0f;
    goto rz_pos;
rz_neg:
    if (dy >= -180.0f) {
        goto rz_done;
    }
    dy += 360.0f;
    goto rz_neg;
rz_done:
    dx *= scale;
    dy *= scale;
    dz *= scale;
    dx += key[-1];
    dy += key[0];
    dz += key[1];
    scale = -dx;
    if (flags & 1) {
        dx = scale;
    }
    scale = -dy;
    if (flags & 2) {
        dy = scale;
    }
    scale = -dz;
    if (flags & 4) {
        dz = scale;
    }
    dx *= 11930465.0f;
    dy *= 11930465.0f;
    dz *= 11930465.0f;
    obj->angle[0] = dx;
    obj->angle[1] = dy;
    obj->angle[2] = dz;
    n = ctx->frame - ctx->count + 2;
    return n < 0 ? 0 : n;
}

/* Detach the object from its task (clear gObjFlagHasTask and the task link), free
   it and end the calling task. */
void ObjFreeAndExit(SceneObject *object)
{
    object->flags &= ~gObjFlagHasTask;
    object->task = 0;
    ObjFree(object);
    TaskExit();
}
