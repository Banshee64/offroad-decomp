/* kmc-flags: -g */
/* Thread that drops an object (mode 0: half bounce, else 0.75) onto the
   collision grid: it spins and falls, hands a lost triangle to
   func_8004A640, bounces off the ground with a sound, and once it settles
   (mode != 1) slides to rest along D_8015E5DC. The scratch float f is
   address-taken (sp+0x18) and every assignment to it is stored. As in
   func_8004B7D8 the ground and bounce fields are read through pointers,
   which keeps those loads after the stores to f; k carries the
   D_80096984 value and then the lost triangle, t the ground value and the
   landing height, and each `x = ...; x *= scale;` sits on two lines. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    float *radius;
    s32 unk8;
} Tri;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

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
    float *pos;
    union {
        float bounce;
        s32 count;
    } u;
    float prev;
    float delta;
} Self;

extern void func_80018238(s32, Obj *, s32);
extern s32 func_8002837C(float *);
extern float func_8003DA6C(float, float, s32 *, void *, Tri **, s32 *);
extern s32 func_8003E38C(Tri *, s32, s32, s32);
extern float func_80040AF0(float, float, s32 *, void *, void *);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern float *func_8004A238(Obj *);
extern float func_8004A464(void);
extern s32 func_8004A53C(Obj *, Self *);
extern void func_8004A640(Tri *, Obj *, Self *);
extern float D_8006D17C;
extern s32 D_8007F96C;
extern s32 *D_80082784;
extern s32 D_800959A8;
extern s32 D_80096304;
extern float D_80096308;
extern s32 D_80096984[];
extern s32 D_800969AC;
extern Cell *D_80103AFC;
extern Self *D_80106000;
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

extern Vec3 D_8012C354;
extern Vec3 D_8015E5DC;

void func_80049B84(s32 mode)
{
    Self *self;
    Obj *o;
    float f;
    float dt;
    float d;
    float scale;
    float x;
    float z;
    float t;
    float *pos;
    float *g;
    float *bounce;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    s32 c;
    s32 m;

    scale = 0.75f;
    if (mode == 0) {
        scale = 0.5f;
    }
    self = D_80106000;
    o = self->obj;
    hi = *(u16 *)&o->id;
    o->self = self;
    o->flags |= 0x20000;
    id = hi & 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prev = 0;
    self->delta = 0;
    self->u.bounce = self->vy;
fall:
    dt = D_800969AC;
    f = dt * self->spinx;
    o->rx += func_8002837C(&f);
    f = dt * self->spiny;
    o->ry += func_8002837C(&f);
    f = dt * self->spinz;
    o->rz += func_8002837C(&f);
    o->x += dt * self->vx;
    o->y += dt * self->vy;
    self->vy += dt * -D_8006D17C;
    dt *= self->vz;
    o->z += dt;
    self->pos = pos = func_8004A238(o);
    D_8012C354.x = pos[0];
    D_8012C354.y = pos[1];
    D_8012C354.z = pos[2];
    D_80082784[self->cell]--;
    f = func_8003DA6C(o->x, o->z, &self->cell, &D_8015E5DC, &self->tri, &self->surface);
    k = D_80096984[0];
    m = o->unk8;
    c = self->cell;
    if (f != 1.1754942e-38f) {
        self->ground = f;
        o->unk8 = func_8003E38C(self->tri, k, c, m);
    } else {
        k = (s32)self->tri;
        self->tri = 0;
        self->surface = -1;
        if (k != 0) {
            func_8004A640((Tri *)k, o, self);
            if (((D_80103AFC[self->cell].flags >> 1) & 1) & (mode == 0)) {
                if (self->sound > 0) {
                    func_80018238(self->sound, o, self->volume);
                }
            }
        }
    }
    id = self->cell;
    D_80082784[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    o->id = id;
    if (self->tri != 0) {
        o->node = self->tri->unk8;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = D_8012C354.y + o->y;
    f = f - d;
    if (!(f >= 0.0f)) {
        f = f + o->y;
        g = &self->ground;
        t = *g;
        f = f - t;
        d = f;
        if (D_80103AFC[self->cell].flags & 2) {
            d -= self->prev;
            self->prev = f;
            self->delta = d;
            if (!(d < 0.0f)) {
                f = func_80040AF0(o->x, o->z, &self->cell, &D_80096304, &D_800959A8);
                if (f != 1.1754942e-38f) {
                    t = func_8004A464() + o->y;
                    if (!(t < f)) {
                        f = D_80096308;
                        f = f * self->vy;
                        self->vy = f;
                        d = D_800969AC;
                        f = f * d;
                        f = f + o->y;
                        o->y = f;
                        if (self->sound > 0) {
                            func_80018238(self->sound, o, self->volume);
                        }
                    }
                }
            }
        }
next:
        func_80043FBC(0, 1);
        goto fall;
    }
    f = f + o->y;
    o->y = f;
    d = self->vy;
    if (d >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        func_80018238(self->sound, o, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vx;
    x *= scale;
    f = x;
    z = self->vz;
    z *= scale;
    f = z;
    bounce = &self->u.bounce;
    d = *bounce;
    d *= scale;
    *bounce = d;
    self->vx = x;
    self->vz = z;
    self->vy = d;
    d *= 0.5f;
    if (D_8006D17C < d) {
        goto next;
    }
    if (mode != 1) {
        self->u.count = 18;
        self->vx = D_8015E5DC.x;
        self->vy = D_8015E5DC.y;
        self->vz = D_8015E5DC.z;
        n = func_8004A53C(o, self);
        do {
            func_80043FBC(0, 1);
            dt = D_800969AC;
            n -= D_800969AC;
            if (n < 0) {
                dt += n;
            }
            f = dt * self->spinx;
            o->rx += func_8002837C(&f);
            f = dt * self->spiny;
            o->ry += func_8002837C(&f);
            f = dt * self->spinz;
            o->rz += func_8002837C(&f);
            f = func_8004A238(o)[1];
            f = f + o->y;
            g = &self->ground;
            f = *g - f;
            f = f + o->y;
            o->y = f;
        } while (n > 0);
    }
    o->self = 0;
    o->flags &= ~0x20000;
    o->flags &= ~D_8007F96C;
    func_80043FF0();
}
