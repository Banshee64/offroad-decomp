/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u8 unk0[0xC];
    s16 normal;
    u8 unkE[0x10 - 0xE];
    s16 v1;
    u16 v0;
    s16 v3;
    u16 v2;
} Face;

extern s32 D_800949FC;
extern float D_8012C1F4[3];
extern float *D_8007F87C;
extern Face *D_80096364;
extern float *D_8015E5CC;
extern float *D_80096A80;

/* Return whether the query point (-D_8012C1F4[0], -D_8012C1F4[2]) lies
   inside the face's triangle or quad in the X/Z plane (even-odd rule).
   With a nonzero `facing`, faces whose normal Y points the other way are
   rejected. On a hit the face's corners are copied to D_8007F87C and the
   face is remembered. The normal address is built in two steps, as retail
   adds D_800949FC to the vertex base before the normal offset. */
s32 func_80040648(Face *face, float *points, float facing)
{
    s32 idx[4];
    s32 n;
    s32 i;
    s32 j;
    s32 inside;
    float qx;
    float qz;
    float cz;
    float pz;
    float *out;
    float ny;
    s8 *nrm;

    nrm = (s8 *)points + D_800949FC;
    nrm += face->normal * 4;
    ny = nrm[2] * 0.0078125f;
    if (facing != 0.0f && ny * facing <= 0.0f) {
        return 0;
    }
    idx[1] = face->v1;
    idx[0] = face->v0;
    idx[3] = face->v3;
    idx[2] = face->v2;
    n = 4;
    qx = -D_8012C1F4[0];
    qz = -D_8012C1F4[2];
    if (idx[2] == idx[3]) {
        n = 3;
    }
    inside = 0;
    for (i = 0, j = n - 1; i < n; j = i++) {
        cz = points[idx[i] + 2];
        pz = points[idx[j] + 2];
        if (((cz <= qz) & (qz < pz)) || ((pz <= qz) & (qz < cz))) {
            if (qx - points[idx[i]]
                < (points[idx[j]] - points[idx[i]]) * (qz - cz) / (pz - cz)) {
                inside = !inside;
            }
        }
    }
    if (inside == 1) {
        out = D_8007F87C;
        for (i = 0; i < n; i++) {
            out[i * 2] = D_8012C1F4[0] + points[idx[i]];
            out[i * 2 + 1] = D_8012C1F4[2] + points[idx[i] + 2];
        }
        D_80096364 = face;
        D_8015E5CC = points;
        D_80096A80 = points + idx[0];
    }
    return inside;
}
