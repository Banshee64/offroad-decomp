/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"

extern float *D_80100100;
extern float D_801067F0[3][4];
extern float D_801067F4, D_80106804, D_8010680C, D_80106814, D_8010681C;
extern u8 D_800D5500;
extern OffroadProjectedRecord D_801033F8[];
extern void func_80013E7C(void *, void *, OffroadProjectedRecord *);

/* Plane-gated model draw. The signed plane distance is accumulated over two
 * statements and then added to the Z term (retail's Z + (X + Y) order).
 * The state byte is set to 0x80 for the duration and restored on both exits;
 * jump2 cross-jumping merges the culled path's restore into the shared tail,
 * and its extra reference is what gives `saved` s2 ahead of `owner`. */
void func_80013AC8(void *owner, OffroadModelSubmesh *model)
{
    float *camera = D_80100100;
    float *translation = &D_801067F0[0][3];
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
    saved = D_800D5500;
    D_800D5500 = 0x80;
    if (side < 0.0f) {
        D_800D5500 = saved;
        return;
    }
    product = D_80102070;
    func_8001317C((float (*)[4])(camera + 3), (float (*)[4])(translation - 3), product);
    D_80102070[0][3] += D_80100100[6];
    D_80102070[1][3] += D_80100100[10];
    D_80102070[2][3] += D_80100100[14];
    last = model->lods[0].vertexLast;
    source = (float *)(unsigned long)model->lods[0].vertexSource;
    output = D_801033F8;
    func_80017370(product, &source, last, &output);
    last = model->lods[0].faceLast;
    face = (u8 *)(unsigned long)model->lods[0].faceDescriptors;
    for (; last >= 0; last--) {
        func_80013E7C(owner, face, D_801033F8);
        face += 24;
    }
    D_800D5500 = saved;
}
