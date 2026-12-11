/* kmc-flags: -g */
#include "offroad_collision.h"

typedef struct {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x30 - 0x18];
    RacerVec3 pos;
    u8 pad3C[0x48 - 0x3C];
    s32 *sheet;
    s32 image;
    s32 palette;
    SceneModel *model;
} Obj;

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 xy[8];
    s32 unk28, unk2C, unk30, unk34;
    s32 unk38;
} DrawTri;

extern Obj *gMarkers[];
extern RacerVec3 *gXformVertsPtr;
extern u32 gLow16Mask;
extern DrawTri gBlitCmd;
extern void GfxDrawSprite(DrawTri *);

/* For each of the four objects in gMarkers (skipping empty slots and flag
   4), project the model's vertices to x/y (pos + scale * vertex, scale
   0.8 - 0.4 * z) into gXformVertsPtr, then send each triangle through
   gBlitCmd to the textured-quad renderer GfxDrawSprite. */
void MarkerDraw(void)
{
    s32 i;
    s32 j;
    Obj *o;
    SceneModel *m;
    RacerVec3 *v;
    CollFace *t;
    float s;
    DrawTri *d;
    float *p;

    for (i = 0; i < 4; i++) {
        o = gMarkers[i];
        if (o == 0 || (o->flags & 4)) {
            continue;
        }
        s = 0.8f - o->pos.z * 0.4f;
        v = gXformVertsPtr;
        m = o->model;
        p = (float *)m->verts;
        for (j = 0; j <= m->lastVert; j++) {
            v->x = o->pos.x + s * p[0];
            v->y = o->pos.y - s * p[1];
            p += 3;
            v++;
        }
        v = gXformVertsPtr;
        t = m->faces;
        d = &gBlitCmd;
        for (j = 0; j <= m->lastFace; j++) {
            d->unk0 = t->tex & gLow16Mask;
            p = &((float *)v)[t->vert[0] & gLow16Mask];
            d->xy[0] = p[0];
            d->xy[1] = p[1];
            p = &((float *)v)[FACE_HI(t->vert[0])];
            d->xy[2] = p[0];
            d->xy[3] = p[1];
            p = &((float *)v)[t->vert[1] & gLow16Mask];
            d->xy[4] = p[0];
            d->xy[5] = p[1];
            p = &((float *)v)[FACE_HI(t->vert[1])];
            d->xy[6] = p[0];
            d->xy[7] = p[1];
            d->unk28 = t->unk4 & gLow16Mask;
            d->unk2C = FACE_HI(t->unk4);
            d->unk30 = t->unk8 & gLow16Mask;
            d->unk34 = FACE_HI(t->unk8);
            d->unk38 = o->palette + t->normal;
            d->unk4 = o->sheet[FACE_HI(t->tex)] + o->image;
            GfxDrawSprite(d);
            t++;
        }
    }
}
