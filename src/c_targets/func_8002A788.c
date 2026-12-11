/* Keyframe interpolation (852 bytes): position and wrapped rotation of the
 * context object between keys frame and frame + 1. Matching notes:
 * - Timer loop: do-while entered by goto (retail j + bgezl).
 * - As in 8002A67C: the time scale goes through dx (`dx = c->timer;
 *   scale *= dx;`) and the key base through a (`a = c->keys; ... a = a +
 *   frame`), so sched1 does not hoist their loads as birthing insns;
 *   `frame *= 24` is a byte offset (frame's own register).
 * - Each difference loads the current key first (`dx = *a; dx = *b++ -
 *   dx;`), so the sums reload the keys as retail does.
 * - dx/dy/dz are reused for the angle differences, and the angles are
 *   scaled to binary angle units in place (`dx *= 11930465.0f`).
 * - The flag negations go through scale (dead by then): `scale = -dx; if
 *   (flags & 1) dx = scale;` gives retail's neg.s before the branch and
 *   mov.s in it, and its f8.
 * - The third angle is wrapped using the second angle's test, as in retail. */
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
    ObjKeyCtx *c;
    SceneObject *o;
    s32 t;
    s32 frame;
    float *a;
    float *b;
    float dx;
    float dy;
    float dz;
    s32 n;

    c = gCurrentTask;
    frame = c->frame;
    t = c->timer + gFrameTicks;
    c->timer = t;
    goto next;
    do {
        c->timer = t;
        frame++;
    next:;
    } while ((t -= period) >= 0);
    if (frame > c->count - 2) {
        frame = c->count - 2;
    }
    c->frame = frame;
    a = c->keys;
    dx = c->timer;
    scale *= dx;
    frame *= 24;
    b = (float *)((u8 *)a + frame);
    b += 6;
    a = (float *)((u8 *)a + frame);
    o = c->obj;
    dx = *a;
    dx = *b++ - dx;
    a++;
    dx *= scale;
    dy = *a++;
    dy = *b++ - dy;
    dy *= scale;
    dz = *a;
    dz = *b++ - dz;
    dz *= scale;
    dx += a[-2];
    dy += a[-1];
    o->pos.x = dx;
    a++;
    dx = *a;
    dx = *b++ - dx;
    dz += a[-1];
    o->pos.y = dy;
    o->pos.z = dz;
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
    a++;
    dy = *a;
    dy = *b++ - dy;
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
    dz = a[1];
    dz = *b - dz;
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
    dx += a[-1];
    dy += a[0];
    dz += a[1];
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
    o->angle[0] = dx;
    o->angle[1] = dy;
    o->angle[2] = dz;
    n = c->frame - c->count + 2;
    return n < 0 ? 0 : n;
}
