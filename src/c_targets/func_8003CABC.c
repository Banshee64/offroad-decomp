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
   gBlitCmd to the textured-quad renderer GfxDrawSprite (vertex walks the
   model vertices, then the projected ones). */
void MarkerDraw(void)
{
    s32 i;
    s32 j;
    SceneObject *marker;
    SceneModel *model;
    RacerVec3 *xformed;
    CollFace *face;
    float scale;
    DrawBlit *blit;
    float *vertex;

    for (i = 0; i < 4; i++) {
        marker = gMarkers[i];
        if (marker == 0 || (marker->flags & 4)) {
            continue;
        }
        scale = 0.8f - marker->pos.z * 0.4f;
        xformed = gXformVertsPtr;
        model = marker->model;
        vertex = (float *)model->verts;
        for (j = 0; j <= model->lastVert; j++) {
            xformed->x = marker->pos.x + scale * vertex[0];
            xformed->y = marker->pos.y - scale * vertex[1];
            vertex += 3;
            xformed++;
        }
        xformed = gXformVertsPtr;
        face = model->faces;
        blit = &gBlitCmd;
        for (j = 0; j <= model->lastFace; j++) {
            blit->flags = face->tex & gLow16Mask;
            vertex = &((float *)xformed)[face->vert[0] & gLow16Mask];
            blit->x0 = vertex[0];
            blit->y0 = vertex[1];
            vertex = &((float *)xformed)[FACE_HI(face->vert[0])];
            blit->x1 = vertex[0];
            blit->y1 = vertex[1];
            vertex = &((float *)xformed)[face->vert[1] & gLow16Mask];
            blit->x2 = vertex[0];
            blit->y2 = vertex[1];
            vertex = &((float *)xformed)[FACE_HI(face->vert[1])];
            blit->x3 = vertex[0];
            blit->y3 = vertex[1];
            blit->st[0] = face->uv01 & gLow16Mask;
            blit->st[1] = FACE_HI(face->uv01);
            blit->st[2] = face->uv23 & gLow16Mask;
            blit->st[3] = FACE_HI(face->uv23);
            blit->texture = marker->imageBase + face->normal;
            blit->palette = ((s32 *)marker->paletteTable)[FACE_HI(face->tex)] + marker->paletteBase;
            GfxDrawSprite(blit);
            face++;
        }
    }
}
