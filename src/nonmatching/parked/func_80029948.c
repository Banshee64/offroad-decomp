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
 * t f4) and the scheduling of the dot-product loads.
 * 2026-10-27 (pass 43): kscore 404 -> 174 raw, 164 -> 45 masked
 * (semtest sem/harness.c, 3,000 seeds identical to the pass-38 draft;
 * the harness catches 8 of 8 mutants). Levers:
 * - The ctx position words are read and written as `*(float *)&ctx[i]`
 *   (ctx is an s32 word array). That MEM is not MEM_IN_STRUCT (the
 *   address is a cast, not a PLUS_EXPR), so sched keeps the address-taken
 *   scalar `f` stores ordered against it: retail's early f stores.
 * - The done block (func_8002AADC + return) sits inside the front-advance
 *   branch; the loop-top test jumps into it (retail's layout).
 * - `CF(11) += f; f = CF(11);` (fz store before the f store); seg as
 *   `seg = a; seg -= b;` (seg takes f20, inv f22 as retail); step as
 *   `step = D_800969AC; step = step * f;` and the y blend split
 *   (`t = t * inv; k = k * t; k = k + y;`) for retail's -g nops.
 * - One s32 n carries every short int value retail keeps in a2 (cell
 *   byte, D_800D5318, the rotZ step, the timer, the new cell).
 * - Wait-loop test split per line with reused floats (s = x term, c = z
 *   term, t = sum); collision-call args through s/d; prologue
 *   `c = f; ... c = step * c; f = c;`; angle results through d.
 * Left: FP register choices (prologue c f14, wait-loop temps), retail's
 * D_80096984 / (s32)step loads ahead of the collision and timer branches,
 * and the fall block's k * t placement. A structurally closer variant
 * (masked 34, raw 206; run dot product split per line, f stored three
 * times) is p43/i4/alt_func_80029948_masked34.c (pass-43 scratch).
 */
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


extern s32 *D_80106000;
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
extern void func_80043EEC(s32 *, void (*)(void));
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
#define CF(i) (*(float *)&ctx[i])

void func_80029948(void)
{
    s32 *ctx;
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
    obj = ((Obj *)ctx[5]);
    D_800D5318 = 0;
    D_8009042C = 0;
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
    s = func_8004239C(obj->rotY, &f);
    step = obj->model->halflen;
    c = f;
    k = s * step;
    k = k + obj->x;
    CF(9) = k;
    k = obj->y;
    CF(10) = k;
    CF(13) = k;
    c = step * c;
    f = c;
    f = obj->z + f;
    CF(11) = f;
    CF(12) = obj->x - s * step;
    CF(14) = obj->z - c;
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
    k = front[1].x;
    k = k - front->x;
    f = f - front->z;
    s = CF(9) - front->x;
    s *= k;
    c = CF(11) - front->z;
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
    s = CF(9) - rear->x;
    s *= k;
    c = CF(11) - rear->z;
    c *= f;
    t = c + s;
    if (!(t < 0.0f)) {
        rear++;
        ctx[8]++;
    }
    goto wait;
run:
    func_80043FBC(0, 1);
    if (!(ctx[7] < last)) {
        goto done;
    }
    if (D_8009042C != 0) {
        float tenth;
        float big;

        ctx[3] = (ctx[3] & ~0x200) | 0x400;
        tenth = 0.1f;
        k = func_80046888() * tenth;
        t = k;
        k = k + 0.9f;
        s = D_801020A0 * k;
        f = 0.7f - t;
        CF(6) = s;
        f = D_801020A4 * f;
        CF(7) = f;
        k = k * D_801020A8;
        CF(8) = k;
        t = D_800969AC;
        s = s * t;
        k = k * t;
        f = t * f;
        s = s + obj->x;
        t = obj->y + f;
        k = k + obj->z;
        obj->x = s;
        f = t;
        obj->z = k;
        obj->y = t;
        CF(9) = func_80046888() * 11930465.0f;
        big = 35791396.0f;
        CF(10) = func_80046888() * big * tenth;
        CF(11) = func_80046888() * tenth * big + big;
        t = D_800969AC;
        k = k * t;
        n = k;
        obj->rotZ += n;
        ctx[12] = 750;
        ctx[13] = 255;
        func_80043EEC(ctx, func_8004AC8C);
        func_80043FBC(0, 1);
        return;
    }
    f = 158.4f;
    if (D_80105D84 != 0) {
        f = 164.2f;
    }
    seg = front[1].dist;
    seg -= front->dist;
    step = D_800969AC;
    step = step * f;
    inv = func_80042A30(seg);
    k = func_8004239C(ctx[15], &f) * step;
    f = step * f;
    k = k + CF(9);
    CF(9) = k;
    CF(11) += f;
    f = CF(11);
    t = ((front[1].x - front->x) * (k - front->x) + (front[1].z - front->z) * (f - front->z)) * inv - seg;
    if (!(t < 0.0f)) {
        inv = t;
        ctx[7]++;
        front++;
        if (!(ctx[7] < last)) {
done:
            func_8002AADC(obj);
            return;
        }
        t = front[1].z;
        d = func_80042868(front[1].x - front->x, t - front->z);
        ctx[15] = d;
        k = func_8004239C(ctx[15], &f) * inv;
        f = inv * f;
        k = k + front->x;
        CF(9) = k;
        f = front->z + f;
        CF(11) = f;
        seg = front[1].dist;
        s = func_80042A30(seg - front->dist);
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
    d = CF(9);
    s = CF(11);
    if (func_8003DE0C(d, s, &ctx[17], &D_80100110, (Tri **)&ctx[19], &ctx[21]) != 1.1754942e-38f) {
        obj->unk20 = ((Tri *)ctx[19])->unk8;
        obj->unk8 = func_8003E38C(((Tri *)ctx[19]), D_80096984, ctx[17], obj->unk8);
    } else {
        obj->unk8 = 0;
        obj->unk20 += (s32)step;
    }
    seg = rear[1].dist;
    seg -= rear->dist;
    inv = func_80042A30(seg);
    k = func_8004239C(ctx[16], &f) * step;
    f = step * f;
    k = k + CF(12);
    CF(12) = k;
    CF(14) += f;
    f = CF(14);
    t = ((rear[1].x - rear->x) * (k - rear->x) + (rear[1].z - rear->z) * (f - rear->z)) * inv - seg;
    if (!(t < 0.0f)) {
        inv = t;
        rear++;
        ctx[8]++;
        t = rear[1].z;
        d = func_80042868(rear[1].x - rear->x, t - rear->z);
        ctx[16] = d;
        k = func_8004239C(ctx[16], &f) * inv;
        f = inv * f;
        k = k + rear->x;
        CF(12) = k;
        f = rear->z + f;
        CF(14) = f;
        seg = rear[1].dist;
        s = func_80042A30(seg - rear->dist);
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
    d = CF(12);
    s = CF(14);
    if (func_8003DE0C(d, s, &ctx[18], &D_80100110, (Tri **)&ctx[20], &ctx[22]) != 1.1754942e-38f) {
        obj->unk20 = ((Tri *)ctx[20])->unk8;
        obj->unk10 = func_8003E38C(((Tri *)ctx[20]), D_80096984, ctx[18], obj->unk10);
        ctx[23] = 0;
    } else {
        n = D_800969AC + ctx[23];
        ctx[23] = n;
        if (n >= 13) {
            obj->unk10 = 0;
        }
        obj->unk20 += (s32)step;
    }
    k = (CF(9) + CF(12)) * 0.5f;
    obj->x = k;
    k = (CF(10) + CF(13)) * 0.5f;
    obj->y = k;
    k = (CF(11) + CF(14)) * 0.5f;
    obj->z = k;
    obj->rotY = (float)func_80042868(CF(9) - CF(12), CF(11) - CF(14));
    obj->rotX = (float)func_80042868(CF(10) - CF(13), obj->model->halflen + obj->model->halflen);
    D_80082784[ctx[6]]--;
    n = func_80048CF8(obj, ctx[6]);
    ctx[6] = n;
    D_80082784[n]++;
    obj->u18.w = (obj->u18.w & 0xFF00FFFF) | (n << 16);
    goto run;
}
