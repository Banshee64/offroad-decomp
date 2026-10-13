/* PARKED draft (2026-10-12): asm_diff penalty 2463 (first attempt). */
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

void func_8003CABC(void)
{
    s32 i;
    s32 j;
    Obj *o;
    Model *m;
    Vec3f *v;
    Vec3f *src;
    Tri *t;
    float *f;
    float s;

    for (i = 0; i < 4; i++) {
        o = D_80096350[i];
        if (o == 0 || (o->flags & 4)) {
            continue;
        }
        s = 0.8f - o->pos.z * 0.4f;
        v = D_8007F87C;
        m = o->model;
        src = m->verts;
        for (j = 0; j <= m->nverts; j++) {
            v->x = o->pos.x + s * src->x;
            v->y = o->pos.y - s * src->y;
            src++;
            v++;
        }
        f = (float *)D_8007F87C;
        t = m->tris;
        for (j = 0; j <= m->ntris; j++) {
            D_800969F0.unk0 = t->w[0] & D_8007F954;
            D_800969F0.xy[0] = f[t->w[4] & D_8007F954];
            D_800969F0.xy[1] = f[(t->w[4] & D_8007F954) + 1];
            D_800969F0.xy[2] = f[*(s16 *)&t->w[4]];
            D_800969F0.xy[3] = f[*(s16 *)&t->w[4] + 1];
            D_800969F0.xy[4] = f[t->w[5] & D_8007F954];
            D_800969F0.xy[5] = f[(t->w[5] & D_8007F954) + 1];
            D_800969F0.xy[6] = f[*(s16 *)&t->w[5]];
            D_800969F0.xy[7] = f[*(s16 *)&t->w[5] + 1];
            D_800969F0.unk28 = t->w[1] & D_8007F954;
            D_800969F0.unk2C = *(s16 *)&t->w[1];
            D_800969F0.unk30 = t->w[2] & D_8007F954;
            D_800969F0.unk34 = *(s16 *)&t->w[2];
            D_800969F0.unk38 = o->unk50 + t->w[3];
            D_800969F0.unk4 = o->unk48[*(s16 *)&t->w[0]] + o->unk4C;
            func_80015160(&D_800969F0);
            t++;
        }
    }
}
