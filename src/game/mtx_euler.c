/* Euler-angle matrices (0x80042A80-0x800434E0).
 * One retail object: a pad word follows it. */
/* module: 0x80042A80 0x800434E0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"


/* Build the 3x4 basis from three Euler angles (sines returned, cosines
   through the out parameter) plus the position column; MtxEuler is the
   3x3 form. */
void MtxEulerTrans(s32 *angles, float *position, float mtx[][4])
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
    mtx[0][0] = m00;
    mtx[0][1] = m01;
    mtx[0][2] = m02;
    mtx[0][3] = position[0];
    mtx[1][0] = m10;
    mtx[1][1] = m11;
    mtx[1][2] = sa;
    mtx[1][3] = position[1];
    mtx[2][0] = m20;
    mtx[2][1] = m21;
    mtx[2][2] = m22;
    mtx[2][3] = position[2];
}

/* Inverse of MtxEulerTransAndInv's rotation-plus-translation matrix only: the
   transposed rotation and the back-rotated translation. */
void MtxEulerTransInv(s32 *angles, float *pos, MtxF34 *inv)
{
    float cx, cy, cz;
    float sx, sy, sz;
    float px = pos[0];
    float py = pos[1];
    float pz = pos[2];

    sx = AngleSinCosLerp(angles[0], &cx);
    sy = AngleSinCosLerp(angles[1], &cy);
    sz = AngleSinCosLerp(angles[2], &cz);
    inv->m[0][0] = cy * cz + sy * sx * sz;
    inv->m[0][2] = cy * sx * sz - sy * cz;
    inv->m[0][1] = -cx * sz;
    inv->m[0][3] = pz * (sy * cz - cy * sx * sz) - px * (cy * cz + sy * sx * sz) + py * sz * cx;
    inv->m[1][0] = cy * sz - sy * sx * cz;
    inv->m[1][1] = cx * cz;
    inv->m[2][1] = sx;
    inv->m[1][2] = -sy * sz - cy * sx * cz;
    inv->m[1][3] = pz * (sy * sz + cy * sx * cz) + px * (sy * sx * cz - cy * sz) - py * cx * cz;
    inv->m[2][0] = sy * cx;
    inv->m[2][2] = cy * cx;
    inv->m[2][3] = -cx * (px * sy + pz * cy) - py * sx;
}

/* Build the rotation-plus-translation matrix for angles and pos, and its
   inverse (transposed rotation, back-rotated translation). */
void MtxEulerTransAndInv(s32 *angles, float *pos, MtxF34 *mtx, MtxF34 *inv)
{
    float cx, cy, cz;
    float sx, sy, sz;
    float px = pos[0];
    float py = pos[1];
    float pz = pos[2];

    sx = AngleSinCosLerp(angles[0], &cx);
    sy = AngleSinCosLerp(angles[1], &cy);
    sz = AngleSinCosLerp(angles[2], &cz);
    mtx->m[0][0] = cy * cz + sy * sx * sz;
    inv->m[0][0] = mtx->m[0][0];
    mtx->m[0][1] = cy * sz - sy * sx * cz;
    inv->m[1][0] = mtx->m[0][1];
    mtx->m[0][2] = sy * cx;
    inv->m[2][0] = mtx->m[0][2];
    mtx->m[0][3] = px;
    mtx->m[1][0] = -cx * sz;
    inv->m[0][1] = mtx->m[1][0];
    mtx->m[1][1] = cx * cz;
    inv->m[1][1] = mtx->m[1][1];
    mtx->m[1][2] = sx;
    inv->m[2][1] = mtx->m[1][2];
    mtx->m[1][3] = py;
    mtx->m[2][0] = cy * sx * sz - sy * cz;
    inv->m[0][2] = mtx->m[2][0];
    mtx->m[2][1] = -sy * sz - cy * sx * cz;
    inv->m[1][2] = mtx->m[2][1];
    mtx->m[2][2] = cy * cx;
    inv->m[2][2] = mtx->m[2][2];
    mtx->m[2][3] = pz;
    inv->m[0][3] = pz * (sy * cz - cy * sx * sz) - px * (cy * cz + sy * sx * sz) + py * sz * cx;
    inv->m[1][3] = pz * (sy * sz + cy * sx * cz) + px * (sy * sx * cz - cy * sz) - py * cx * cz;
    inv->m[2][3] = -cx * (px * sy + pz * cy) - py * sx;
}

/* dst = src (rows 0-2, columns 0-2) times the rotation built from the three
   angles. The rotation terms are written inline in every statement; named
   temporaries change GCC's register allocation. */
void MtxMulEuler(s32 *angles, MtxF34 *src, MtxF34 *dst)
{
    float cx, cy, cz;
    float sx, sy, sz;

    sx = AngleSinCosLerp(angles[0], &cx);
    sy = AngleSinCosLerp(angles[1], &cy);
    sz = AngleSinCosLerp(angles[2], &cz);
    dst->m[0][0] = src->m[0][0] * (cy * cz + sy * sx * sz) - src->m[0][1] * cx * sz + src->m[0][2] * (cy * sx * sz - sy * cz);
    dst->m[0][1] = src->m[0][0] * (cy * sz - sy * sx * cz) + src->m[0][1] * cx * cz - src->m[0][2] * (sy * sz + cy * sx * cz);
    dst->m[0][2] = src->m[0][0] * sy * cx + src->m[0][1] * sx + src->m[0][2] * cy * cx;
    dst->m[1][0] = src->m[1][0] * (cy * cz + sy * sx * sz) - src->m[1][1] * cx * sz + src->m[1][2] * (cy * sx * sz - sy * cz);
    dst->m[1][1] = src->m[1][0] * (cy * sz - sy * sx * cz) + src->m[1][1] * cx * cz - src->m[1][2] * (sy * sz + cy * sx * cz);
    dst->m[1][2] = src->m[1][0] * sy * cx + src->m[1][1] * sx + src->m[1][2] * cy * cx;
    dst->m[2][0] = src->m[2][0] * (cy * cz + sy * sx * sz) - src->m[2][1] * cx * sz + src->m[2][2] * (cy * sx * sz - sy * cz);
    dst->m[2][1] = src->m[2][0] * (cy * sz - sy * sx * cz) + src->m[2][1] * cx * cz - src->m[2][2] * (sy * sz + cy * sx * cz);
    dst->m[2][2] = src->m[2][0] * sy * cx + src->m[2][1] * sx + src->m[2][2] * cy * cx;
}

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
