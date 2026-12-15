/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"
#include "offroad_camera.h"

extern u8 gDrawAlpha;
extern OffroadProjectedRecord gSubXformVerts[]; /* GfxDrawFace takes it as words: (s32 *) */

/* Plane-gated model draw. The signed plane distance is accumulated over two
 * statements and then added to the Z term (retail's Z + (X + Y) order).
 * The state byte is set to 0x80 for the duration and restored on both exits;
 * jump2 cross-jumping merges the culled path's restore into the shared tail,
 * and its extra reference is what gives `saved` s2 ahead of `owner`. */
void ObjDrawPlaneCulledPart(SceneObject *owner, OffroadModelSubmesh *model)
{
    Camera *camera = gCamera;
    float *translation = &gCullPartMtx[0][3];
    float side, dx;
    u32 saved;
    float (*product)[4];
    float *source;
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    dx = gCullPartMtx[0][1] * (camera->eye.x - *translation);
    dx += gCullPartMtx[1][1] * (camera->eye.y - gCullPartMtx[1][3]);
    side = gCullPartMtx[2][1] * (camera->eye.z - gCullPartMtx[2][3]) + dx;
    saved = gDrawAlpha;
    gDrawAlpha = 0x80;
    if (side < 0.0f) {
        gDrawAlpha = saved;
        return;
    }
    product = gPartMtx;
    MtxMulRot34(camera->mtx, (float (*)[4])(translation - 3), product);
    gPartMtx[0][3] += gCamera->mtx[0][3];
    gPartMtx[1][3] += gCamera->mtx[1][3];
    gPartMtx[2][3] += gCamera->mtx[2][3];
    last = model->lods[0].vertexLast;
    source = (float *)(unsigned long)model->lods[0].vertexSource;
    output = gSubXformVerts;
    VecTransformProject(product, &source, last, &output);
    last = model->lods[0].faceLast;
    face = (u8 *)(unsigned long)model->lods[0].faceDescriptors;
    for (; last >= 0; last--) {
        GfxDrawFace(owner, (DrawFace *)face, (s32 *)gSubXformVerts);
        face += 24;
    }
    gDrawAlpha = saved;
}
