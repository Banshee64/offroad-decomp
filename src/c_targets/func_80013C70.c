/* kmc-flags: -g */
#include "offroad_draw.h"
#include "offroad_projection.h"

extern u8 gDrawAlpha;
extern s32 gViewIndex;
extern Camera *gCamera;
extern float gBillboardMtx[3][4];
extern OffroadProjectedRecord gSubXformVerts[];
extern void GfxDrawFace(SceneObject *, DrawFace *, OffroadProjectedRecord *);

/* Draw a list of billboard objects (ObjDrawWheel's pending list): each is
 * placed at its position with the shared billboard rotation, its model's four
 * vertices projected and its first face drawn at the object's alpha; the
 * object's view depth is recorded. The caller supplies a nonempty list.
 * Links are read (and cleared) after face submission. */
void ObjDrawSpriteList(SceneObject *item) {
    u8 savedState = gDrawAlpha;
    Camera *camera;
    SceneModel *model;
    SceneObject *next;
    float *source;
    OffroadProjectedRecord *destination;
loop:
        camera = gCamera;
        gPartMtx[0][3] = camera->mtx[0][0] * item->pos.x + camera->mtx[0][1] * item->pos.y + camera->mtx[0][2] * item->pos.z + camera->mtx[0][3];
        gPartMtx[1][3] = camera->mtx[1][0] * item->pos.x + camera->mtx[1][1] * item->pos.y + camera->mtx[1][2] * item->pos.z + camera->mtx[1][3];
        gPartMtx[2][3] = camera->mtx[2][0] * item->pos.x + camera->mtx[2][1] * item->pos.y + camera->mtx[2][2] * item->pos.z + camera->mtx[2][3];
        item->viewDepth[gViewIndex] = gPartMtx[2][3];
        model = item->model;
        gPartMtx[0][0] = gBillboardMtx[0][0];
        gPartMtx[0][1] = gBillboardMtx[0][1];
        gPartMtx[0][2] = gBillboardMtx[0][2];
        gPartMtx[1][0] = gBillboardMtx[1][0];
        gPartMtx[1][1] = gBillboardMtx[1][1];
        gPartMtx[1][2] = gBillboardMtx[1][2];
        gPartMtx[2][0] = gBillboardMtx[2][0];
        gPartMtx[2][1] = gBillboardMtx[2][1];
        gPartMtx[2][2] = gBillboardMtx[2][2];
        source = model->verts;
        destination = gSubXformVerts;
        VecTransformProject(gPartMtx, &source, 3, &destination);
        gDrawAlpha = item->alpha;
        GfxDrawFace(item, model->faces, gSubXformVerts);
        next = item->next;
        item->next = 0;
        item = next;
        if (item) goto loop; /* not do-while: a loop construct compiles 11 words shorter (loop.c) */
    gDrawAlpha = savedState;
}
