/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"

typedef struct OffroadWheelModel {
    float headerValue;
    u32 reserved04[6];
    OffroadModelLodRecord lods[OFFROAD_SUBMESH_LOD_COUNT];
} OffroadWheelModel;

extern s32 gObjLod, gDrawModelRadius;
extern OffroadProjectedRecord gSubXformVerts[];
extern void GfxDrawMesh(u8 *, void *, OffroadProjectedRecord *);
extern void GfxDrawFace(u8 *, void *, OffroadProjectedRecord *);
extern void ObjDrawSpriteList(void *);

/* The third argument points to the body's BodyWheel on entry. Its home slot is
 * then reused as the projection cursor (passed by address) and finally as the
 * sprite-list pointer. Its x is read as *(float *)cursor (BodyWheel.x at
 * offset 0): the member form compiles to a different schedule. `selected`
 * is a u32 word: the LOD index, then the selected record address, then the
 * sprite list. */
void ObjDrawWheel(float height, void *unusedResource, void *cursor, float transform[][4], u8 *owner) {
    BodyWheel *wheel;
    u32 selected;
    u32 *scan;
    float *source;
    float (*product)[4];
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    scan = (u32 *)((BodyWheel *)cursor)->model;
    selected = gObjLod;
    gDrawModelRadius = ((OffroadWheelModel *)scan)->headerValue;
    scan += OFFROAD_SUBMESH_LOD_OFFSET / 4;
    transform[0][3] = *(float *)cursor;
    selected *= 5;
    selected = (u32)(unsigned long)(scan + selected);
    transform[1][3] = ((BodyWheel *)cursor)->y;
    transform[2][3] = height;
    product = gPartMtx;
    MtxMulRot34(gModelViewMtx, transform, product);
    wheel = cursor;
    scan = (u32 *)(unsigned long)selected;
    output = gSubXformVerts;
    cursor = output;
    selected -= OFFROAD_SUBMESH_LOD_OFFSET;
    last = *scan++;
    gPartMtx[0][3] += gModelViewMtx[0][3];
    gPartMtx[1][3] += gModelViewMtx[1][3];
    gPartMtx[2][3] += gModelViewMtx[2][3];
    source = (float *)(unsigned long)*scan;
    scan += 2;
    VecTransformProject(product, &source, last, (OffroadProjectedRecord **)&cursor);
    last = *scan++;
    face = (u8 *)(unsigned long)*scan;
    /* The batch renderer expects the selected record minus the header size. */
    if (((s32 *)(unsigned long)selected)[OFFROAD_SUBMESH_LOD_OFFSET / 4] < 32) {
        GfxDrawMesh(owner, (void *)(unsigned long)selected, output);
    } else {
        for (; last >= 0; last--) {
            GfxDrawFace(owner, face, gSubXformVerts);
            face += 24;
        }
    }
    cursor = &wheel->sprites;
    selected = *(u32 *)cursor;
    *(u32 *)cursor = 0;
    if (selected) ObjDrawSpriteList((void *)(unsigned long)selected);
}
