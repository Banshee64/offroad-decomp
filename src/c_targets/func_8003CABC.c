/* kmc-flags: -g */
#include "offroad_collision.h"
#include "offroad_draw.h"

extern SceneObject *gMarkers[];
extern RacerVec3 *gXformVertsPtr;
extern u32 gLow16Mask;
extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* For each of the four objects in gMarkers (skipping empty slots and flag
   4), project the model's vertices to x/y (pos + scale * vertex, scale
   0.8 - 0.4 * z) into gXformVertsPtr, then send each triangle through
   gBlitCmd to the textured-quad renderer GfxDrawSprite. */
void MarkerDraw(void)
{
    s32 i;
    s32 j;
    SceneObject *o;
    SceneModel *m;
    RacerVec3 *v;
    CollFace *t;
    float s;
    DrawBlit *d;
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
            d->flags = t->tex & gLow16Mask;
            p = &((float *)v)[t->vert[0] & gLow16Mask];
            d->x0 = p[0];
            d->y0 = p[1];
            p = &((float *)v)[FACE_HI(t->vert[0])];
            d->x1 = p[0];
            d->y1 = p[1];
            p = &((float *)v)[t->vert[1] & gLow16Mask];
            d->x2 = p[0];
            d->y2 = p[1];
            p = &((float *)v)[FACE_HI(t->vert[1])];
            d->x3 = p[0];
            d->y3 = p[1];
            d->st[0] = t->uv01 & gLow16Mask;
            d->st[1] = FACE_HI(t->uv01);
            d->st[2] = t->uv23 & gLow16Mask;
            d->st[3] = FACE_HI(t->uv23);
            d->texture = o->imageBase + t->normal;
            d->palette = ((s32 *)o->paletteTable)[FACE_HI(t->tex)] + o->paletteBase;
            GfxDrawSprite(d);
            t++;
        }
    }
}
