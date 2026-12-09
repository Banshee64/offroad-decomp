/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_projection.h"

typedef struct OffroadPendingItem {
    u32 next;
    u32 reserved04[9];
    s32 depth[2];
    float position[3];
    u32 reserved3C[6];
    u32 model;
    u32 reserved58;
    u32 renderState;
} OffroadPendingItem;

typedef struct OffroadPendingModel {
    u32 reserved00[8];
    u32 vertices;
    u32 reserved24[2];
    u32 face;
} OffroadPendingModel;

extern u8 gDrawAlpha;
extern s32 gViewIndex;
extern float *gCamera;
extern float gBillboardMtx[3][4];
extern OffroadProjectedRecord gSubXformVerts[];
extern void GfxDrawFace(void *, void *, OffroadProjectedRecord *);

/* The caller supplies a nonempty list. Links are read after face submission. */
void ObjDrawSpriteList(OffroadPendingItem *item) {
    u8 savedState = gDrawAlpha;
    float *camera;
    OffroadPendingModel *model;
    OffroadPendingItem *next;
    float *source;
    OffroadProjectedRecord *destination;
loop:
        camera = gCamera;
        gPartMtx[0][3] = camera[3] * item->position[0] + camera[4] * item->position[1] + camera[5] * item->position[2] + camera[6];
        gPartMtx[1][3] = camera[7] * item->position[0] + camera[8] * item->position[1] + camera[9] * item->position[2] + camera[10];
        gPartMtx[2][3] = camera[11] * item->position[0] + camera[12] * item->position[1] + camera[13] * item->position[2] + camera[14];
        item->depth[gViewIndex] = gPartMtx[2][3];
        model = (OffroadPendingModel *)item->model;
        gPartMtx[0][0] = gBillboardMtx[0][0];
        gPartMtx[0][1] = gBillboardMtx[0][1];
        gPartMtx[0][2] = gBillboardMtx[0][2];
        gPartMtx[1][0] = gBillboardMtx[1][0];
        gPartMtx[1][1] = gBillboardMtx[1][1];
        gPartMtx[1][2] = gBillboardMtx[1][2];
        gPartMtx[2][0] = gBillboardMtx[2][0];
        gPartMtx[2][1] = gBillboardMtx[2][1];
        gPartMtx[2][2] = gBillboardMtx[2][2];
        source = (float *)model->vertices;
        destination = gSubXformVerts;
        VecTransformProject(gPartMtx, &source, 3, &destination);
        gDrawAlpha = item->renderState;
        GfxDrawFace(item, (void *)model->face, gSubXformVerts);
        next = (OffroadPendingItem *)item->next;
        item->next = 0;
        item = next;
        if (item) goto loop;
    gDrawAlpha = savedState;
}
