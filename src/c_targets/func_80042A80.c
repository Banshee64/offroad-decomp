/* kmc-flags: -g */
#include "offroad_types.h"
extern float AngleSinCosLerp(s32, float *);

/* Build the 3x4 basis from three phase angles (sines returned, cosines
   through the out parameter) plus the position column; 800433A4 is the
   3x3 form. */
void MtxEulerTrans(s32 *phases, float *position, float m[][4])
{
    float cos[3];
    float sa, sb, sc;
    float m00, m01, m02, m10, m11, m20, m21, m22;

    sa = AngleSinCosLerp(phases[0], &cos[0]);
    sb = AngleSinCosLerp(phases[1], &cos[1]);
    sc = AngleSinCosLerp(phases[2], &cos[2]);
    m00 = cos[1] * cos[2] + sb * sa * sc;
    m01 = cos[1] * sc - sb * sa * cos[2];
    m02 = sb * cos[0];
    m10 = -cos[0] * sc;
    m11 = cos[0] * cos[2];
    m20 = cos[1] * sa * sc - sb * cos[2];
    m21 = -sb * sc - cos[1] * sa * cos[2];
    m22 = cos[1] * cos[0];
    m[0][0] = m00;
    m[0][1] = m01;
    m[0][2] = m02;
    m[0][3] = position[0];
    m[1][0] = m10;
    m[1][1] = m11;
    m[1][2] = sa;
    m[1][3] = position[1];
    m[2][0] = m20;
    m[2][1] = m21;
    m[2][2] = m22;
    m[2][3] = position[2];
}
