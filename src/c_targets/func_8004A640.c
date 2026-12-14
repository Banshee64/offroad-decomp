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
#include "offroad_collision.h"
#include "offroad_object.h"

extern TrackSection *gTrackSections;
extern s32 gFrameTicks;
extern s32 AngleAtan2(float, float);
extern float AngleSinCos(s32, float *);

/* Bounce off the guard rail: find the cell holding `it`, then the next two
   flag-0x100 items after it (crossing into following cells), and reflect
   ctx's velocity off the segment between them (0.95 restitution), moving
   obj by one frame of the new velocity. Without a segment the velocity is
   zeroed. */
void ObjRailBounce(TrackItem *it, SceneObject *obj, SceneTask *ctx)
{
    s32 d;
    s32 off;
    TrackSection *cell;
    s32 n;
    s32 cellFlags;
    float c;
    TrackItem *q;
    float s;
    u32 mask;
    float k;
    float t;
    float a;
    float vx;
    float sn;
    float dt;
    float p;

    cell = &gTrackSections[ctx->cell];
    q = (TrackItem *)cell->data;
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    q = ((TrackSectionData *)q)->items;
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
    cellFlags = cell->flags;
    cell++;
    it = (TrackItem *)cell->data;
    if (cellFlags < 0) {
        goto stop;
    }
    n = ((TrackSectionData *)it)->groupCount[0];
    n += ((TrackSectionData *)it)->groupCount[1];
    n += ((TrackSectionData *)it)->groupCount[2];
    it = ((TrackSectionData *)it)->items;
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
    cellFlags = cell->flags;
    cell++;
    q = (TrackItem *)cell->data;
    if (cellFlags < 0) {
        goto stop;
    }
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    n--;
    q = ((TrackSectionData *)q)->items;
    goto test2;
prev:
    if (cell->flags & 1) {
        goto stop;
    }
    cell--;
    q = (TrackItem *)cell->data;
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    q = ((TrackSectionData *)q)->items;
    goto top;
stop:
    ctx->vel[0] = 0.0f;
    ctx->vel[2] = 0.0f;
    return;
found2:
    k = q->pos.x;
    t = q->pos.z;
    s = AngleSinCos(AngleAtan2(k - it->pos.x, t - it->pos.z), &c);
    k = c * ctx->vel[0];
    a = -s;
    a *= ctx->vel[2];
    a += k;
    a *= -0.95f;
    sn = s;
    s *= ctx->vel[0];
    s += c * ctx->vel[2];
    p = s * sn;
    s *= c;
    t = a * c;
    vx = t + p;
    s -= a * sn;
    ctx->vel[0] = vx;
    ctx->vel[2] = s;
    c = vx;
    dt = gFrameTicks;
    c = dt * c;
    c = obj->pos.x + c;
    obj->pos.x = c;
    obj->pos.z = s * dt + obj->pos.z;
}
