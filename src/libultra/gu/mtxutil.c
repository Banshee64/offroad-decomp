/* libultra: guMtxF2L, guMtxIdentF, guMtxIdent. One retail object (mtxutil.o in the SDK archive). */
/* module: 0x8005D420 0x8005D6A0 */
#include "offroad_types.h"
#include "offroad_names.h"

/* guMtxF2L: separate integer and fractional halves of pairs of 16.16 values. */
void guMtxF2L(float mf[4][4], u32 *matrix)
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
void guMtxL2F(float mf[4][4], u32 *matrix)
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

/* guMtxIdentF: fill a float matrix with the identity. */
void guMtxIdentF(float m[4][4]) {
    int row;

    for (row = 0; row < 4; row++) {
        int col;

        for (col = 0; col < 4; col++) {
            if (row == col) {
                m[row][col] = 1.0f;
            } else {
                m[row][col] = 0.0f;
            }
        }
    }
}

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

void guMtxIdent(u32 *matrix)
{
    float mf[4][4];
    identity(mf);
    pack(mf, matrix);
}
