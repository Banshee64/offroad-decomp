/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"

extern float *gCamera;
extern float gCullPartMtx[3][4];
extern float D_801067F4, D_80106804, D_8010680C, D_80106814, D_8010681C;
extern u8 gDrawAlpha;
extern OffroadProjectedRecord gSubXformVerts[];
extern void GfxDrawFace(void *, void *, OffroadProjectedRecord *);

/* Plane-gated model draw. The signed plane distance is accumulated over two
 * statements and then added to the Z term (retail's Z + (X + Y) order).
 * The state byte is set to 0x80 for the duration and restored on both exits;
 * jump2 cross-jumping merges the culled path's restore into the shared tail,
 * and its extra reference is what gives `saved` s2 ahead of `owner`. */
void ObjDrawPlaneCulledPart(void *owner, OffroadModelSubmesh *model)
{
    float *camera = gCamera;
    float *translation = &gCullPartMtx[0][3];
    float side, dx;
    u32 saved;
    float (*product)[4];
    float *source;
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    dx = D_801067F4 * (camera[15] - *translation);
    dx += D_80106804 * (camera[16] - D_8010680C);
    side = D_80106814 * (camera[17] - D_8010681C) + dx;
    saved = gDrawAlpha;
    gDrawAlpha = 0x80;
    if (side < 0.0f) {
        gDrawAlpha = saved;
        return;
    }
    product = gPartMtx;
    MtxMulRot34((float (*)[4])(camera + 3), (float (*)[4])(translation - 3), product);
    gPartMtx[0][3] += gCamera[6];
    gPartMtx[1][3] += gCamera[10];
    gPartMtx[2][3] += gCamera[14];
    last = model->lods[0].vertexLast;
    source = (float *)(unsigned long)model->lods[0].vertexSource;
    output = gSubXformVerts;
    VecTransformProject(product, &source, last, &output);
    last = model->lods[0].faceLast;
    face = (u8 *)(unsigned long)model->lods[0].faceDescriptors;
    for (; last >= 0; last--) {
        GfxDrawFace(owner, face, gSubXformVerts);
        face += 24;
    }
    gDrawAlpha = saved;
}
