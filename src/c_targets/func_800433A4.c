/* kmc-flags: -g */
#include "offroad_types.h"
extern float AngleSinCosLerp(s32, float *);

/* Build only the 3x3 basis from three Euler angles (sines returned,
   cosines through the out parameter); MtxEulerTrans is the 3x4 form. */
void MtxEuler(s32 *angles, float mtx[][4])
{
    float cosines[3];
    float sa, sb, sc;
    float m00, m01, m02, m10, m11, m20, m21, m22;

    sa = AngleSinCosLerp(angles[0], &cosines[0]);
    sb = AngleSinCosLerp(angles[1], &cosines[1]);
    sc = AngleSinCosLerp(angles[2], &cosines[2]);
    m00 = cosines[1] * cosines[2] + sb * sa * sc;
    m01 = cosines[1] * sc - sb * sa * cosines[2];
    m02 = sb * cosines[0];
    m10 = -cosines[0] * sc;
    m11 = cosines[0] * cosines[2];
    m20 = cosines[1] * sa * sc - sb * cosines[2];
    m21 = -sb * sc - cosines[1] * sa * cosines[2];
    m22 = cosines[1] * cosines[0];
    mtx[1][2] = sa;
    mtx[0][2] = m02;
    mtx[1][1] = m11;
    mtx[2][2] = m22;
    mtx[1][0] = m10;
    mtx[0][0] = m00;
    mtx[0][1] = m01;
    mtx[2][0] = m20;
    mtx[2][1] = m21;
}
