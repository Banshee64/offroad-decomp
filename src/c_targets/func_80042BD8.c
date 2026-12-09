/* kmc-flags: -g */
#include "offroad_types.h"

extern float AngleSinCosLerp(s32, float *);

typedef struct {
    float m[3][4];
} Mtx;

/* Inverse of MtxEulerTransAndInv's rotation-plus-translation matrix only: the
   transposed rotation and the back-rotated translation. */
void MtxEulerTransInv(s32 *angles, float *pos, Mtx *inv)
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
