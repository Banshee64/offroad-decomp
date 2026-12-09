/* kmc-flags: -g */
#include "offroad_types.h"

extern float AngleSinCosLerp(s32, float *);

typedef struct {
    float m[4][4];
} Mtx;

/* dst = src (rows 0-2, columns 0-2) times the rotation built from the three
   angles. The rotation terms are written inline in every statement; named
   temporaries change GCC's register allocation. */
void MtxMulEuler(s32 *angles, Mtx *src, Mtx *dst)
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
