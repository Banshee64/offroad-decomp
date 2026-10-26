/* Parked non-matching draft (2026-10-18, pass 23): two-point path follower
 * (2,620 bytes), 405 differing lines (216 with registers masked). Found:
 * - the fall block's 0.1 and 35791396 constants sit in block-local variables;
 *   local-alloc then takes f20/f22 there, and k lands in f24 as in retail.
 * - the cosine scratch is a plain scalar (retail never reloads it after
 *   struct stores, so it is not an array or struct).
 * - `k = s * step; k = k + x;` keeps CSE from reusing `s * step` (the
 *   expression's register is overwritten), so retail recomputes it.
 * - after `inv = t` in an advance branch, CSE makes the longer-lived register
 *   canonical. With one shared `t`, t outlives inv, so t is used across the
 *   calls and takes a saved register. A separate front variable fixes the
 *   front block. Reassigning t inside the branch fixes both (try
 *   `t = rear[1].z;` feeding the angle call), but that moves the other FP
 *   registers.
 * 2026-10-26 (pass 38): kscore 397 -> 404 raw, masked 182 -> 164.
 *   - Prologue in retail order (fx, fy/ry, f, fz, then rx = x - s * step and
 *     rz = z - c).
 *   - `n` also holds D_800D5318 in the wait loop (retail a2 for both).
 *   - One `t` for both points, reassigned to the next node's z before the
 *     angle call in each advance branch: t no longer lives across the calls,
 *     so step takes f26 and the frame is 88 as in retail.
 *   Left: inv takes f20 and seg f22 (retail the reverse; inv's priority
 *   0.489 vs seg 0.448), t lands in f16 (retail f4), and the f stores to
 *   24(sp) sink to the end of each block. Retail keeps them before the ctx
 *   loads, which suggests the ctx position fields were not in-struct
 *   accesses (a struct field load with a varying address is never ordered
 *   after a fixed scalar store). Path nodes as a float pointer (front[4]
 *   etc.) order the front loads after the stores too, unlike retail (431).
 * Next: the FP allocation order (retail seg f20, inv f22, k f24, step f26,
 * t f4) and the scheduling of the dot-product loads. */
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

typedef struct {
    u8 pad0[0xC];
    u32 flags;
    u8 pad10[4];
    Obj *obj;
    union {
        struct {
            s32 cell;
            s32 idxF;
            s32 idxR;
            float fx, fy, fz;
            float rx, ry, rz;
        } run;
        struct {
            float vx, vy, vz;
            float sx, sy, sz;
            s32 a, b;
        } fall;
    } u;
    s32 angF;
    s32 angR;
    s32 cellF;
    s32 cellR;
    Tri *triF;
    Tri *triR;
    s32 surfF;
    s32 surfR;
    s32 timer;
} Ctx;

extern Ctx *D_80106000;
extern s32 *D_8006D468;
extern s32 D_800D5318;
extern s32 D_8009042C;
extern s32 D_80105D84;
extern s32 D_800969AC;
extern s32 D_80096984;
extern s32 *D_80082784;
extern float D_801020A0, D_801020A4, D_801020A8;
extern s32 D_80100110;
extern void func_80043FBC(s32, s32);
extern void func_80043EEC(Ctx *, void (*)(void));
extern s32 func_800323F4(s32);
extern float func_8004239C(s32, float *);
extern float func_80042A30(float);
extern s32 func_80042868(float, float);
extern float func_80046888(void);
extern float func_8003DE0C(float, float, s32 *, void *, Tri **, s32 *);
extern s32 func_8003E38C(Tri *, s32, s32, s32);
extern s32 func_80048CF8(Obj *, s32);
extern void func_8002AADC(Obj *);
extern void func_8004AC8C(void);

/* Two-point path follower: the front and rear points of the object each
   walk the shared path (front node pointer `front`, rear `rear`); the object
   sits midway between them, faces from rear to front and is pitched by the
   height difference. Until D_800D5318 is set it only tracks its start
   nodes; when D_8009042C is set it is thrown off with a random spin. */
void func_80029948(void)
{
    Ctx *ctx;
    Obj *obj;
    PathNode *rear;
    PathNode *front;
    s32 last;
    s32 n;
    float f;
    float s;
    float k;
    float step;
    float inv;
    float seg;
    float t;
    float d;
    float c;

    ctx = D_80106000;
    rear = (PathNode *)D_8006D468;
    obj = ctx->obj;
    D_800D5318 = 0;
    D_8009042C = 0;
    ctx->u.run.idxF = 0;
    ctx->u.run.idxR = 0;
    ctx->triF = 0;
    ctx->triR = 0;
    ctx->timer = 0;
    ctx->surfF = -1;
    ctx->surfR = -1;
    last = *(s32 *)rear - 1;
    n = obj->u18.b[1];
    ctx->u.run.cell = n;
    ctx->cellF = n;
    ctx->cellR = n;
    ctx->angF = obj->rotY;
    ctx->angR = obj->rotY;
    s = func_8004239C(obj->rotY, &f);
    step = obj->model->halflen;
    k = s * step;
    k = k + obj->x;
    ctx->u.run.fx = k;
    k = obj->y;
    ctx->u.run.fy = k;
    ctx->u.run.ry = k;
    f = step * f;
    c = f;
    f = obj->z + f;
    ctx->u.run.fz = f;
    ctx->u.run.rx = obj->x - s * step;
    ctx->u.run.rz = obj->z - c;
    rear = (PathNode *)((s32 *)rear + 1);
    front = rear;
wait:
    func_80043FBC(0, 1);
    n = D_800D5318;
    if (n != 0) {
        goto run;
    }
    n = func_800323F4((float)obj->unk20 - 51200.0f);
    D_800D5318 = n;
    if (n != 0) {
        goto run;
    }
    f = front[1].z;
    k = front[1].x - front->x;
    f = f - front->z;
    d = (ctx->u.run.fz - front->z) * f + (ctx->u.run.fx - front->x) * k;
    if (!(d < 0.0f)) {
        front++;
        ctx->u.run.idxF++;
    }
    f = rear[1].z;
    k = rear[1].x - rear->x;
    f = f - rear->z;
    d = (ctx->u.run.fz - rear->z) * f + (ctx->u.run.fx - rear->x) * k;
    if (!(d < 0.0f)) {
        rear++;
        ctx->u.run.idxR++;
    }
    goto wait;
run:
    func_80043FBC(0, 1);
    if (!(ctx->u.run.idxF < last)) {
        goto done;
    }
    if (D_8009042C != 0) {
        float tenth;
        float big;

        ctx->flags = (ctx->flags & ~0x200) | 0x400;
        tenth = 0.1f;
        k = func_80046888() * tenth;
        t = k;
        k = k + 0.9f;
        s = D_801020A0 * k;
        f = 0.7f - t;
        ctx->u.fall.vx = s;
        f = D_801020A4 * f;
        ctx->u.fall.vy = f;
        k = k * D_801020A8;
        ctx->u.fall.vz = k;
        t = D_800969AC;
        s = s * t;
        f = t * f;
        k = k * t;
        t = obj->y + f;
        k = k + obj->z;
        s = s + obj->x;
        obj->z = k;
        obj->x = s;
        f = t;
        obj->y = t;
        ctx->u.fall.sx = func_80046888() * 11930465.0f;
        big = 35791396.0f;
        ctx->u.fall.sy = func_80046888() * big * tenth;
        ctx->u.fall.sz = func_80046888() * tenth * big + big;
        k = k * D_800969AC;
        obj->rotZ += (s32)k;
        ctx->u.fall.a = 750;
        ctx->u.fall.b = 255;
        func_80043EEC(ctx, func_8004AC8C);
        func_80043FBC(0, 1);
        return;
    }
    f = 158.4f;
    if (D_80105D84 != 0) {
        f = 164.2f;
    }
    seg = front[1].dist - front->dist;
    step = D_800969AC * f;
    inv = func_80042A30(seg);
    k = func_8004239C(ctx->angF, &f) * step;
    f = step * f;
    k = k + ctx->u.run.fx;
    ctx->u.run.fx = k;
    f = ctx->u.run.fz + f;
    ctx->u.run.fz = f;
    t = ((front[1].z - front->z) * (f - front->z) + (front[1].x - front->x) * (k - front->x)) * inv - seg;
    if (!(t < 0.0f)) {
        inv = t;
        ctx->u.run.idxF++;
        front++;
        if (!(ctx->u.run.idxF < last)) {
            goto done;
        }
        t = front[1].z;
        ctx->angF = (float)func_80042868(front[1].x - front->x, t - front->z);
        k = func_8004239C(ctx->angF, &f) * inv;
        f = inv * f;
        k = k + front->x;
        ctx->u.run.fx = k;
        f = front->z + f;
        ctx->u.run.fz = f;
        seg = front[1].dist;
        s = func_80042A30(seg - front->dist);
        t = inv;
        inv = s;
    }
    k = front[1].y;
    k = k - front->y;
    k = k * (t * inv) + front->y;
    k = k - obj->model->yoff;
    ctx->u.run.fy = k;
    if (func_8003DE0C(ctx->u.run.fx, ctx->u.run.fz, &ctx->cellF, &D_80100110, &ctx->triF, &ctx->surfF) != 1.1754942e-38f) {
        obj->unk20 = ctx->triF->unk8;
        obj->unk8 = func_8003E38C(ctx->triF, D_80096984, ctx->cellF, obj->unk8);
    } else {
        obj->unk8 = 0;
        obj->unk20 += (s32)step;
    }
    seg = rear[1].dist - rear->dist;
    inv = func_80042A30(seg);
    k = func_8004239C(ctx->angR, &f) * step;
    f = step * f;
    k = k + ctx->u.run.rx;
    ctx->u.run.rx = k;
    f = ctx->u.run.rz + f;
    ctx->u.run.rz = f;
    t = ((rear[1].z - rear->z) * (f - rear->z) + (rear[1].x - rear->x) * (k - rear->x)) * inv - seg;
    if (!(t < 0.0f)) {
        inv = t;
        rear++;
        ctx->u.run.idxR++;
        t = rear[1].z;
        ctx->angR = (float)func_80042868(rear[1].x - rear->x, t - rear->z);
        k = func_8004239C(ctx->angR, &f) * inv;
        f = inv * f;
        k = k + rear->x;
        ctx->u.run.rx = k;
        f = rear->z + f;
        ctx->u.run.rz = f;
        seg = rear[1].dist;
        s = func_80042A30(seg - rear->dist);
        t = inv;
        inv = s;
    }
    k = rear[1].y;
    k = k - rear->y;
    k = k * (t * inv) + rear->y;
    k = k - obj->model->yoff;
    ctx->u.run.ry = k;
    if (func_8003DE0C(ctx->u.run.rx, ctx->u.run.rz, &ctx->cellR, &D_80100110, &ctx->triR, &ctx->surfR) != 1.1754942e-38f) {
        obj->unk20 = ctx->triR->unk8;
        obj->unk10 = func_8003E38C(ctx->triR, D_80096984, ctx->cellR, obj->unk10);
        ctx->timer = 0;
    } else {
        ctx->timer = D_800969AC + ctx->timer;
        if (ctx->timer >= 13) {
            obj->unk10 = 0;
        }
        obj->unk20 += (s32)step;
    }
    k = (ctx->u.run.fx + ctx->u.run.rx) * 0.5f;
    obj->x = k;
    k = (ctx->u.run.fy + ctx->u.run.ry) * 0.5f;
    obj->y = k;
    k = (ctx->u.run.fz + ctx->u.run.rz) * 0.5f;
    obj->z = k;
    obj->rotY = (float)func_80042868(ctx->u.run.fx - ctx->u.run.rx, ctx->u.run.fz - ctx->u.run.rz);
    obj->rotX = (float)func_80042868(ctx->u.run.fy - ctx->u.run.ry, obj->model->halflen + obj->model->halflen);
    D_80082784[ctx->u.run.cell]--;
    ctx->u.run.cell = func_80048CF8(obj, ctx->u.run.cell);
    D_80082784[ctx->u.run.cell]++;
    obj->u18.w = (obj->u18.w & 0xFF00FFFF) | (ctx->u.run.cell << 16);
    goto run;
done:
    func_8002AADC(obj);
}
