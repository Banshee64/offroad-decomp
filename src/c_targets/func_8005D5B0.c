#include "offroad_types.h"

/* guMtxIdent: build a float identity, then pack the RSP 16.16 matrix.
 * Separate inline scopes preserve the original compiler's register allocation. */
static __inline__ void identity(float mf[4][4])
{
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            if (i == j) mf[i][j] = 1.0f;
            else mf[i][j] = 0.0f;
}
static __inline__ void pack(float mf[4][4], u32 *matrix)
{
    int i, j;
    s32 e1, e2;
    u32 *ai, *af;
    ai = matrix;
    af = matrix + 8;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = (s32)(mf[i][j * 2] * 65536.0f);
            e2 = (s32)(mf[i][j * 2 + 1] * 65536.0f);
            *ai++ = (e1 & 0xFFFF0000) | (((u32)e2 >> 16) & 0xFFFF);
            *af++ = (((u32)e1 << 16) & 0xFFFF0000) | (e2 & 0xFFFF);
        }
}

void func_8005D5B0(u32 *matrix)
{
    float mf[4][4];
    identity(mf);
    pack(mf, matrix);
}
