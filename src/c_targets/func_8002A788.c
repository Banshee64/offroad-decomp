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
/* kmc-flags: -g */
#include "offroad_object.h"

extern s32 gFrameTicks;
extern ObjKeyCtx *gCurrentTask;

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

    ctx = gCurrentTask;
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
