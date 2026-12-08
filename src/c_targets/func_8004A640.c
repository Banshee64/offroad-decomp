/* kmc-flags: -g */
/* Guard-rail bounce. Matched in pass 56 (2026-12-08).
 * Forms with retail evidence:
 * - The prev path repeats the block header and jumps back to `n--`; jump2
 *   merges the header into the entry one (retail's label at 8004a670).
 * - s is an accumulator: `sn = s;` (retail mov.s f10,f0), then s is updated
 *   in place (f0) into the new vz. Because s changes, CSE keeps the copy.
 * - a is built in place (f2); `a = -s; a *= ...` gives retail's line nops.
 * - k holds q->x and c * vx (f14); t holds q->z and a * c (f6).
 * - dt is read between the first two writes to c, so the dead-looking
 *   `c = vx` store survives as in retail. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x14 - 0x4];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Item; /* 36 bytes */

typedef struct {
    u8 unk0[0x28];
    s32 n0;
    s32 n1;
    s32 n2;
    u8 unk34[0x44 - 0x34];
    Item items[1];
} Block;

typedef struct {
    s32 flags;
    u8 unk4[0x8];
    Block *block;
} Cell; /* 16 bytes */

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
} Obj;

typedef struct {
    u8 unk0[0x18];
    float vx;
    float vy;
    float vz;
    u8 unk24[0x38 - 0x24];
    s32 cell;
} Ctx;

extern Cell *D_80103AFC;
extern s32 D_800969AC;
extern s32 func_800426E8(float, float);
extern float func_800421A8(s32, float *);

/* Bounce off the guard rail: find the cell holding `it`, then the next two
   flag-0x100 items after it (crossing into following cells), and reflect
   ctx's velocity off the segment between them (0.95 restitution), moving
   obj by one frame of the new velocity. Without a segment the velocity is
   zeroed. */
void func_8004A640(Item *it, Obj *o, Ctx *ctx)
{
    s32 d;
    s32 off;
    Cell *cell;
    s32 n;
    s32 f;
    float c;
    Item *q;
    float s;
    u32 mask;
    float k;
    float t;
    float a;
    float vx;
    float sn;
    float dt;
    float p;

    cell = &D_80103AFC[ctx->cell];
    q = (Item *)cell->block;
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    q = ((Block *)q)->items;
top:
    n--;
    off = (s32)it - (s32)q;
    if (0 > off) {
        goto prev;
    }
    d = n - off;
    n = d + 1;
    mask = 0x100;
    if (d <= 0) {
        goto next1;
    }
    goto dec1;
loop1:
    if (it->flags & mask) {
        goto found1;
    }
    it++;
dec1:
    n--;
    if (n >= 0) {
        goto loop1;
    }
next1:
    f = cell->flags;
    cell++;
    it = (Item *)cell->block;
    if (f < 0) {
        goto stop;
    }
    n = ((Block *)it)->n0;
    n += ((Block *)it)->n1;
    n += ((Block *)it)->n2;
    it = ((Block *)it)->items;
    goto dec1;
found1:
    n--;
    q = it + 1;
    if (n < 0) {
        goto next2;
    }
test2:
    if (n < 0) {
        goto next2;
    }
loop2:
    n--;
    if (q->flags & mask) {
        goto found2;
    }
    q++;
    if (n >= 0) {
        goto loop2;
    }
next2:
    f = cell->flags;
    cell++;
    q = (Item *)cell->block;
    if (f < 0) {
        goto stop;
    }
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    n--;
    q = ((Block *)q)->items;
    goto test2;
prev:
    if (cell->flags & 1) {
        goto stop;
    }
    cell--;
    q = (Item *)cell->block;
    n = ((Block *)q)->n0;
    n += ((Block *)q)->n1;
    n += ((Block *)q)->n2;
    q = ((Block *)q)->items;
    goto top;
stop:
    ctx->vx = 0.0f;
    ctx->vz = 0.0f;
    return;
found2:
    k = q->x;
    t = q->z;
    s = func_800421A8(func_800426E8(k - it->x, t - it->z), &c);
    k = c * ctx->vx;
    a = -s;
    a *= ctx->vz;
    a += k;
    a *= -0.95f;
    sn = s;
    s *= ctx->vx;
    s += c * ctx->vz;
    p = s * sn;
    s *= c;
    t = a * c;
    vx = t + p;
    s -= a * sn;
    ctx->vx = vx;
    ctx->vz = s;
    c = vx;
    dt = D_800969AC;
    c = dt * c;
    c = o->x + c;
    o->x = c;
    o->z = s * dt + o->z;
}
