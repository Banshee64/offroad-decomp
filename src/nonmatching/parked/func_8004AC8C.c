/* Parked non-matching draft (2026-10-18): kscore 7 lines (asm_diff 95 before); the settle block now matches (w = *q in the first dot term).
 * Left: the dot product register/load order. The
 * object-thread template plus a tilt test and a settle loop. The dot
 * product walks both pointers with post-increments (`*p++`, `q += 4`) so the
 * pointer ends past N.z and CSE cannot reuse it for the later D_8015E5DC
 * reads; the third N element goes through k2, the second product is `d`,
 * and `d` also holds the -0.5 constant (that gives d its f6). Left: the
 * third term's matrix load and k2 swap f4/f0, and in the settle block the
 * second x result and the z result swap f8/f2 (x2 inherits x1's f2
 * preference, so z2 avoids f2), with the 0.5 constant in f8 for f10.
 * 2026-10-19: `f = *q * *p++;` (no w) fixes the first dot term: local-alloc
 * ties the product to a dying block-local operand, and w is a global pseudo
 * (set in several blocks), so with `w = *q` the tie goes to the *p value.
 * Without w assigned there the settle block's allocation shifts (14 lines);
 * w in the other terms or a separate settle variable did not recover it.
 * 2026-10-27 (pass 43): 7 -> 5. The third product goes through w
 * (`k2 = *p++; w = k2 * *q; dt = f + d + w;`): w is global, so the
 * product is not tied to a dying local and takes w's f4, with k2 in f4 and
 * the matrix value in f0, which matches retail's registers for that term.
 * Only the load order is left (retail loads the matrix value first).
 * Term 1: w must stay `w = *q; f = w * *p++;`. That multiply is what gives
 * w a preference for f2 (set_preference, op0 to a local in f2), and
 * expand_preferences passes it to the settle block's `z - w` result
 * (z dies there). Without it, prune_preferences leaves f2 in that
 * pseudo's regs_someone_prefers and it takes f10 (14 lines). Retail's
 * `*q * *p++` term 1 therefore needs some other f2 preference on w; none
 * of the w/a/dt/k2 operand placements tried provides one. Pointer order
 * (q in v0 whenever both terms are `*q * *p++`) is a local-alloc tie:
 * after CSE, reusing p/q in later blocks leaves them block-local.
 * Semtest: sem/ac_dot.c (dot block, 5,000 seeds, bit-identical; the
 * (f + w) + d mutant differs in 716).
 * 2026-10-27 (pass 45): 5 -> 2. Term 3 goes into k2 (`k2 = *p++ * *q;
 * dt = f + d + k2;`) and the settle block's z conversion reuses k2
 * (`k2 = func_8002837C(&z); z -= k2;`, same-type reuse); term 1 is plain
 * `f = *q * *p++` (retail ties the product to the q value), and the settle
 * compares use the literal -0.5f instead of d. Mechanism (global.c): k2 dies
 * into dt at the sum without conflicting with it, so expand_preferences
 * gives k2 dt's preferences (f2 from the fall block's dt * a product, whose
 * local is f2); z - k2 then inherits f2, so z2 takes f2 and x2 f8 as in
 * retail, with no f2 copy of the matrix value needed. With d holding -0.5,
 * d is live across the settle block and loses f6 to k2/z2's f6 preference.
 * Left (2 words): term 3's loads. Retail loads the matrix value first (q f4,
 * p f0, q-load before p-load). Written `*q * *p++`, sched1 puts the q-load
 * first and local-alloc then ranks q above p (equal refs, q's life shorter),
 * swapping the pointers to v0/v1. Retail's p must outrank q (more refs, or q
 * not a local qty); no natural source found. Semtest: sem/ac.c (dot block +
 * settle wrap, 5,000 seeds identical; z <= -0.5 mutant differs in 584). */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    float *radius;
    s32 unk8;
} Tri;

typedef struct Obj {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    s32 id;
    u8 unk1C[0x20 - 0x1C];
    s32 node;
    u8 unk24[0x30 - 0x24];
    float x;
    float y;
    float z;
    s32 rx;
    s32 ry;
    s32 rz;
    s32 unk48;
    u8 unk4C[0x58 - 0x4C];
    struct Self *self;
} Obj;

typedef struct Self {
    u8 unk0[0x14];
    Obj *obj;
    float vx;
    float vy;
    float vz;
    float spinx;
    float spiny;
    float spinz;
    s32 sound;
    s32 volume;
    s32 cell;
    Tri *tri;
    s32 surface;
    float ground;
    union {
        float *pos;
        float dspinx;
    } u48;
    float bounce;
    float dspinz;
    union {
        float tilt;
        s32 count;
    } u54;
} Self;

extern void func_80018238(s32, Obj *, s32);
extern s32 func_8002837C(float *);
extern float func_8003DE0C(float, float, s32 *, void *, Tri **, s32 *);
extern s32 func_8003E38C(Tri *, s32, s32, s32);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern float *func_8004A238(Obj *);
extern void func_8004A4A8(Obj *, Self *, float *, float *);
extern void func_8004B4CC(Self *, float);
extern float D_8006D17C;
extern s32 D_8007F96C;
extern s32 *D_80082784;
extern s32 D_80096984[];
extern s32 D_800969AC;
extern float D_800969C4[];
extern Self *D_80106000;
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

extern Vec3 D_8012C354;
extern Vec3 D_8015E5DC;

void func_8004AC8C(void)
{
    Self *self;
    Obj *o;
    float f;
    float x;
    float z;
    float dt;
    float d;
    float *pos;
    float *g;
    float *bounce;
    float *p;
    float *q;
    float k2;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    float w;
    float a;

    self = D_80106000;
    o = self->obj;
    id = *(u16 *)&o->id;
    o->self = self;
    o->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->u48.pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->u54.count = 0;
    f = self->vy;
    self->bounce = f;
    if (self->spinx > 59652324.0f) {
        self->spinx = 59652324.0f;
    }
fall:
    dt = D_800969AC;
    f = dt * self->spinx;
    o->rx += func_8002837C(&f);
    f = dt * self->spiny;
    o->ry += func_8002837C(&f);
    f = dt * self->spinz;
    o->rz += func_8002837C(&f);
    w = dt * self->vx;
    o->x += w;
    f = dt * self->vy;
    o->y += f;
    a = -D_8006D17C;
    a *= 1.5f;
    f = dt * a;
    self->vy += f;
    dt *= self->vz;
    o->z += dt;
    self->u48.pos = pos = func_8004A238(o);
    D_8012C354.x = pos[0];
    D_8012C354.y = pos[1];
    D_8012C354.z = pos[2];
    D_80082784[self->cell]--;
    f = func_8003DE0C(o->x, o->z, &self->cell, &D_8015E5DC, &self->tri, &self->surface);
    if (f != 1.1754942e-38f) {
        self->ground = f;
        o->unk8 = func_8003E38C(self->tri, D_80096984[0], self->cell, o->unk8);
    } else {
        self->tri = 0;
        self->surface = -1;
    }
    id = self->cell;
    D_80082784[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    o->id = id;
    n = (s32)self->tri;
    if (n < 0) {
        o->node = ((Tri *)n)->unk8;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = D_8012C354.y + o->y;
    w = f - d;
    f = w;
    if (!(w >= 0.0f)) {
        f = self->u54.tilt;
        if (f != 0.0f) {
            func_8004B4CC(self, (float)D_800969AC);
        }
next:
        func_80043FBC(0, 1);
        goto fall;
    }
    f = w + o->y;
    o->y = f;
    if (self->sound > 0) {
        func_80018238(self->sound, o, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    f = self->vx * 0.7f;
    self->vx = f;
    f = self->vz * 0.7f;
    self->vz = f;
    p = &D_8015E5DC.x;
    q = D_800969C4;
    f = *q * *p++;
    q += 4;
    d = *q * *p++;
    q += 4;
    k2 = *p++ * *q;
    dt = f + d + k2;
    f = dt;
    d = dt;
    if (d < 0.0f) {
        d = -d;
    }
    if (!(d < 0.7071f)) {
        self->u54.tilt = dt;
        f = self->spinx * -0.1f;
        self->spinx = f;
        f = self->spinz * -0.1f;
        self->spinz = f;
    }
    if (self->vy >= 0.0f) {
        goto next;
    }
    f = self->spiny * 0.7f;
    bounce = &self->bounce;
    d = *bounce * 0.7f;
    *bounce = d;
    self->vy = d;
    d *= 0.1f;
    self->spiny = f;
    if (D_8006D17C < d) {
        goto next;
    }
    self->surface = 7;
    self->vx = D_8015E5DC.x;
    self->vy = D_8015E5DC.y;
    self->vz = D_8015E5DC.z;
settle:
    n = self->surface;
    n--;
    self->surface = n;
    if (n >= 0) {
        if (n > 0) {
            n = 11;
        } else {
            n = 10;
        }
        self->u54.count = n;
        func_8004A4A8(o, self, &x, &z);
        x *= 4.656613e-10f;
        z *= 4.656613e-10f;
        n = func_8002837C(&x);
        k2 = func_8002837C(&z);
        f = n;
        x -= f;
        f = 0.0f;
        if (x > 0.5f) {
            f = 1.0f;
        }
        if (x < -0.5f) {
            f = -1.0f;
        }
        x -= f;
        z -= k2;
        f = 0.0f;
        if (z > 0.5f) {
            f = 1.0f;
        }
        if (z < -0.5f) {
            f = -1.0f;
        }
        z -= f;
        x *= 2147483648.0f;
        z *= 2147483648.0f;
        x *= 0.0182f;
        self->spinx = x;
        self->u48.dspinx = x;
        z *= 0.0182f;
        self->spinz = z;
        self->dspinz = z;
spin:
        func_80043FBC(0, 1);
        f = self->spiny * 0.9f;
        z = D_800969AC;
        self->spiny = f;
        o->rx += func_8002837C(&self->spinx);
        z = z * self->spiny;
        o->ry += func_8002837C(&z);
        o->rz += func_8002837C(&self->spinz);
        f = self->spinx;
        f = f + self->u48.dspinx;
        self->spinx = f;
        f = self->spinz;
        f = f + self->dspinz;
        self->spinz = f;
        f = func_8004A238(o)[1];
        f = f + o->y;
        g = &self->ground;
        f = *g - f;
        f = f + o->y;
        o->y = f;
        n = self->u54.count;
        n--;
        if (n > 0) {
            self->u54.count = n;
            goto spin;
        }
        goto settle;
    }
    o->self = 0;
    o->flags &= ~0x20000;
    o->flags &= ~D_8007F96C;
    func_80043FF0();
}
