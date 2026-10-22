/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 w[6]; /* packed pairs: high half via lh, low half & D_8007F954 */
} Tri; /* 24 bytes */

typedef struct {
    u8 pad0[0x1C];
    s32 nverts;   /* last index */
    Vec3f *verts;
    u8 pad24[4];
    s32 ntris;    /* last index */
    Tri *tris;
} Model;

typedef struct {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x30 - 0x18];
    Vec3f pos;
    u8 pad3C[0x48 - 0x3C];
    s32 *unk48;
    s32 unk4C;
    s32 unk50;
    Model *model;
} Obj;

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 xy[8];
    s32 unk28, unk2C, unk30, unk34;
    s32 unk38;
} DrawTri;

extern Obj *D_80096350[];
extern Vec3f *D_8007F87C;
extern u32 D_8007F954;
extern DrawTri D_800969F0;
extern void func_80015160(DrawTri *);

/* For each of the four objects in D_80096350 (skipping empty slots and flag
   4), project the model's vertices to x/y (pos + scale * vertex, scale
   0.8 - 0.4 * z) into D_8007F87C, then send each triangle through
   D_800969F0 to the textured-quad renderer func_80015160. */
void func_8003CABC(void)
{
    s32 i;
    s32 j;
    Obj *o;
    Model *m;
    Vec3f *v;
    Tri *t;
    float s;
    DrawTri *d;
    float *p;

    for (i = 0; i < 4; i++) {
        o = D_80096350[i];
        if (o == 0 || (o->flags & 4)) {
            continue;
        }
        s = 0.8f - o->pos.z * 0.4f;
        v = D_8007F87C;
        m = o->model;
        p = (float *)m->verts;
        for (j = 0; j <= m->nverts; j++) {
            v->x = o->pos.x + s * p[0];
            v->y = o->pos.y - s * p[1];
            p += 3;
            v++;
        }
        v = D_8007F87C;
        t = m->tris;
        d = &D_800969F0;
        for (j = 0; j <= m->ntris; j++) {
            d->unk0 = t->w[0] & D_8007F954;
            p = &((float *)v)[t->w[4] & D_8007F954];
            d->xy[0] = p[0];
            d->xy[1] = p[1];
            p = &((float *)v)[*(s16 *)&t->w[4]];
            d->xy[2] = p[0];
            d->xy[3] = p[1];
            p = &((float *)v)[t->w[5] & D_8007F954];
            d->xy[4] = p[0];
            d->xy[5] = p[1];
            p = &((float *)v)[*(s16 *)&t->w[5]];
            d->xy[6] = p[0];
            d->xy[7] = p[1];
            d->unk28 = t->w[1] & D_8007F954;
            d->unk2C = *(s16 *)&t->w[1];
            d->unk30 = t->w[2] & D_8007F954;
            d->unk34 = *(s16 *)&t->w[2];
            d->unk38 = o->unk50 + t->w[3];
            d->unk4 = o->unk48[*(s16 *)&t->w[0]] + o->unk4C;
            func_80015160(d);
            t++;
        }
    }
}
