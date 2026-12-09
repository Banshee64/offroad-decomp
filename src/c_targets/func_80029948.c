/* ObjFollowPathTwoPointTask: two-point path follower task (2,620 bytes), byte-exact.
 * Source-shape notes (all forced by retail's instructions):
 * - ctx position words are `*(float *)&ctx[i]` (CF): a cast deref is not an
 *   in-struct access, so sched keeps the address-taken `f` stores ordered
 *   against them as retail does.
 * - Values retail loads straight into a variable's register are written as
 *   `s = CF(9); s = s - x;`, `c = front[1].z; c = c - z;`, `k = CF(9);
 *   k = k + CF(12);`, `t = obj->y; t = t + f;`.
 * - Retail loads gCollHitCellIndex (a1) between the collision test's compare and
 *   branch, and truncates step (a0) before the timer test, so both are read
 *   into ints (`m`, `j`) ahead of their branches; `j += obj->unk20` sums in
 *   j's register.
 * - The prologue's step * cos product is its own float `w` (retail f2,
 *   used for f, fz and rz); the run-path dot products are split per line
 *   (retail's -g nops) with the f and CF(11) stores ahead of the node loads.
 * - The fall block's 0.1 and 35791396 constants sit in block-local
 *   variables (retail f20/f22). */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
    float dist;
} PathNode; /* 16 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Tri;

typedef struct {
    u8 pad0[8];
    float yoff;
    u8 padC[0x18 - 0xC];
    float halflen;
} Model;

typedef struct {
    u8 pad0[8];
    s32 unk8;
    u8 padC[4];
    s32 unk10;
    u8 pad14[4];
    union {
        u32 w;
        u8 b[4];
    } u18;
    u8 pad1C[4];
    s32 unk20;
    u8 pad24[0xC];
    float x, y, z;
    s32 rotX, rotY, rotZ;
    u8 pad48[0x54 - 0x48];
    Model *model;
} Obj;


extern s32 *gCurrentTask;
extern s32 *gTwoPointPathNodes;
extern s32 D_800D5318;
extern s32 gPathObjKnocked;
extern s32 gLinkSession;
extern s32 gFrameTicks;
extern s32 gCollHitCellIndex;
extern s32 *gSectionObjCounts;
extern float gKnockedObjVel, D_801020A4, D_801020A8;
extern s32 D_80100110;
extern void TaskWait(s32, s32);
extern void TaskRestart(s32 *, void (*)(void));
extern s32 RaceAnyPlayerPast(s32);
extern float AngleSinCosLerp(s32, float *);
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern float RandSigned(void);
extern float CollGroundHeightSkip(float, float, s32 *, void *, Tri **, s32 *);
extern s32 ObjFindTaggedInList(Tri *, s32, s32, s32);
extern s32 TrackObjSectionAt(Obj *, s32);
extern void ObjFreeAndExit(Obj *);
extern void ObjTumbleTask(void);

/* Two-point path follower: the front and rear points of the object each
   walk the shared path (front node pointer `front`, rear `rear`); the object
   sits midway between them, faces from rear to front and is pitched by the
   height difference. Until D_800D5318 is set it only tracks its start
   nodes; when gPathObjKnocked is set it is thrown off with a random spin. */
#define CF(i) (*(float *)&ctx[i])

void ObjFollowPathTwoPointTask(void)
{
    s32 *ctx;
    Obj *obj;
    PathNode *rear;
    PathNode *front;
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

    ctx = gCurrentTask;
    rear = (PathNode *)gTwoPointPathNodes;
    obj = ((Obj *)ctx[5]);
    D_800D5318 = 0;
    gPathObjKnocked = 0;
    ctx[7] = 0;
    ctx[8] = 0;
    ctx[19] = 0;
    ctx[20] = 0;
    ctx[23] = 0;
    ctx[21] = -1;
    ctx[22] = -1;
    last = *(s32 *)rear - 1;
    n = obj->u18.b[1];
    ctx[6] = n;
    ctx[17] = n;
    ctx[18] = n;
    ctx[15] = obj->rotY;
    ctx[16] = obj->rotY;
    s = AngleSinCosLerp(obj->rotY, &f);
    step = obj->model->halflen;
    c = f;
    k = s * step;
    k = k + obj->x;
    CF(9) = k;
    k = obj->y;
    CF(10) = k;
    CF(13) = k;
    w = step * c;
    f = w;
    f = obj->z + f;
    CF(11) = f;
    s = s * step;
    s = obj->x - s;
    CF(12) = s;
    c = obj->z - w;
    CF(14) = c;
    rear = (PathNode *)((s32 *)rear + 1);
    front = rear;
wait:
    TaskWait(0, 1);
    n = D_800D5318;
    if (n != 0) {
        goto run;
    }
    n = RaceAnyPlayerPast((float)obj->unk20 - 51200.0f);
    D_800D5318 = n;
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
        f = D_801020A4 * f;
        CF(7) = f;
        k = k * D_801020A8;
        CF(8) = k;
        t = gFrameTicks;
        s = s * t;
        k = k * t;
        f = t * f;
        s = s + obj->x;
        t = obj->y;
        t = t + f;
        k = k + obj->z;
        obj->x = s;
        f = t;
        obj->z = k;
        obj->y = t;
        CF(9) = RandSigned() * 11930465.0f;
        big = 35791396.0f;
        CF(10) = RandSigned() * big * tenth;
        CF(11) = RandSigned() * tenth * big + big;
        t = gFrameTicks;
        k = k * t;
        n = k;
        obj->rotZ += n;
        ctx[12] = 750;
        ctx[13] = 255;
        TaskRestart(ctx, ObjTumbleTask);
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
    k = k - obj->model->yoff;
    CF(10) = k;
    s = CF(9);
    c = CF(11);
    t = CollGroundHeightSkip(s, c, &ctx[17], &D_80100110, (Tri **)&ctx[19], &ctx[21]);
    m = gCollHitCellIndex;
    if (t != 1.1754942e-38f) {
        obj->unk20 = ((Tri *)ctx[19])->unk8;
        obj->unk8 = ObjFindTaggedInList(((Tri *)ctx[19]), m, ctx[17], obj->unk8);
    } else {
        obj->unk8 = 0;
        obj->unk20 += (s32)step;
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
    k = k - obj->model->yoff;
    CF(13) = k;
    s = CF(12);
    c = CF(14);
    t = CollGroundHeightSkip(s, c, &ctx[18], &D_80100110, (Tri **)&ctx[20], &ctx[22]);
    m = gCollHitCellIndex;
    if (t != 1.1754942e-38f) {
        obj->unk20 = ((Tri *)ctx[20])->unk8;
        obj->unk10 = ObjFindTaggedInList(((Tri *)ctx[20]), m, ctx[18], obj->unk10);
        ctx[23] = 0;
    } else {
        j = step;
        n = ctx[23];
        n += gFrameTicks;
        ctx[23] = n;
        if (n >= 13) {
            obj->unk10 = 0;
        }
        j += obj->unk20;
        obj->unk20 = j;
    }
    k = CF(9);
    k = k + CF(12);
    k = k * 0.5f;
    obj->x = k;
    k = CF(10);
    k = k + CF(13);
    k = k * 0.5f;
    obj->y = k;
    k = CF(11);
    k = k + CF(14);
    k = k * 0.5f;
    obj->z = k;
    s = CF(9);
    c = CF(11);
    d = AngleAtan2Lerp(s - CF(12), c - CF(14));
    obj->rotY = d;
    s = CF(10);
    d = AngleAtan2Lerp(s - CF(13), obj->model->halflen + obj->model->halflen);
    obj->rotX = d;
    gSectionObjCounts[ctx[6]]--;
    n = TrackObjSectionAt(obj, ctx[6]);
    ctx[6] = n;
    gSectionObjCounts[n]++;
    obj->u18.w = (obj->u18.w & 0xFF00FFFF) | (n << 16);
    goto run;
}
