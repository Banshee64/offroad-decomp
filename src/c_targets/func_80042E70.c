/* kmc-flags: -g */
#include "offroad_types.h"

extern float AngleSinCosLerp(s32, float *);

typedef struct {
    float m[4][4];
} Mtx;

/* Build the rotation-plus-translation matrix for angles and pos, and its
   inverse (transposed rotation, back-rotated translation). */
void MtxEulerTransAndInv(s32 *angles, float *pos, Mtx *mtx, Mtx *inv)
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
