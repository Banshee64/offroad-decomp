/* kmc-flags: -g */
#include "offroad_types.h"
extern float AngleSinCosLerp(s32, float *);

/* Build only the 3x3 basis from three phase angles (sines from the cos[0]ll,
   cosines through the out parameter); 80042A80 is the 3x4 form. */
void MtxEuler(s32 *phases, float m[][4])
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
    m[1][2] = sa;
    m[0][2] = m02;
    m[1][1] = m11;
    m[2][2] = m22;
    m[1][0] = m10;
    m[0][0] = m00;
    m[0][1] = m01;
    m[2][0] = m20;
    m[2][1] = m21;
}
