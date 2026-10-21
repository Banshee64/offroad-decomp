/* kmc-flags: -g */
/* NONMATCHING: penalty 4350 (m2c draft 7035). Keyframe interpolation with
   goto-style angle-wrap loops (retail reloads 180/360 every pass). Left:
   retail loads the current key before the next key in each difference and
   allocates the key pointers/temporaries differently, and the timer loop is
   a while loop whose exit test GCC did not duplicate.
   2026-10-22 (pass 28): kscore 100 -> 97. The timer loop is a do-while
   entered by goto (retail j/bgezl; a while loop's exit test is duplicated by
   jump.c, duplicate_loop_exit_test). Setting b up before a (b = base;
   b += 6; a = base) stops CSE expressing b as a + 24 (masked 37 with that,
   but registers then score 105). Left: float allocation (scale f10, retail
   f8) and the schedule of the three deltas and sums (as in 8002A67C). */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
    s32 rx;
    s32 ry;
    s32 rz;
} Obj;

typedef struct {
    u8 unk0[0x14];
    Obj *obj;
    s32 timer;
    float *keys;
    s32 count;
    s32 frame;
} Anim;

extern s32 D_800969AC;
extern Anim *D_80106000;

/* Advance the current keyframe animation by the frame time and write the
   interpolated position and rotation (degrees) to the object. Returns how
   many frames past the last usable key the animation is (0 while running).
   The third angle is wrapped using the second angle's test, as in retail. */
s32 func_8002A788(s32 period, float scale, s32 flags)
{
    Anim *c;
    Obj *o;
    s32 t;
    s32 frame;
    float *a;
    float *b;
    float s;
    float dx;
    float dy;
    float dz;
    s32 n;

    c = D_80106000;
    frame = c->frame;
    t = c->timer + D_800969AC;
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
    scale *= c->timer;
    frame *= 6;
    b = c->keys + frame;
    a = c->keys + frame;
    b += 6;
    o = c->obj;
    dx = *b++ - *a++;
    dy = *b++ - *a++;
    dz = *b++ - *a++;
    o->x = dx * scale + a[-3];
    dx = *b++ - *a;
    o->y = dy * scale + a[-2];
    o->z = dz * scale + a[-1];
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
    dy = *b++ - *a;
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
    dz = *b - a[1];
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
    dx = dx * scale + a[-1];
    dy = dy * scale + a[0];
    dz = dz * scale + a[1];
    if (flags & 1) {
        dx = -dx;
    }
    if (flags & 2) {
        dy = -dy;
    }
    if (flags & 4) {
        dz = -dz;
    }
    o->ry = dy * 11930465.0f;
    o->rx = dx * 11930465.0f;
    o->rz = dz * 11930465.0f;
    n = c->frame - c->count + 2;
    return n & ~(n >> 31);
}
