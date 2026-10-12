#include "offroad_types.h"

/* guMtxF2L: separate integer and fractional halves of pairs of 16.16 values. */
void func_8005D420(float mf[4][4], u32 *matrix)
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

/* guMtxL2F follows guMtxF2L in the existing indexed range (offset 0x98). */
void func_8005D4B8(float mf[4][4], u32 *matrix)
{
    int i, j;
    u32 e1, e2;
    u32 *ai, *af;
    s32 q1, q2;
    ai = matrix;
    af = matrix + 8;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = (*ai & 0xFFFF0000) | ((*af >> 16) & 0xFFFF);
            e2 = ((*ai++ << 16) & 0xFFFF0000) | (*af++ & 0xFFFF);
            q1 = *(s32 *)&e1;
            q2 = *(s32 *)&e2;
            mf[i][j * 2] = q1 / 65536.0f;
            mf[i][j * 2 + 1] = q2 / 65536.0f;
        }
}
