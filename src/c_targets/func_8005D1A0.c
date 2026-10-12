#include "offroad_types.h"

extern void func_8005D560(float matrix[4][4]);
extern void func_8005D420(float matrix[4][4], u32 *packed);

/* Perspective frustum in the SDK's row-vector matrix convention.
 * KMC must also inline this body into the fixed-point wrapper below. */
__inline__ void func_8005D1A0(float matrix[4][4], float left, float right,
                  float bottom, float top, float near, float far, float scale)
{
    int i, j;
    func_8005D560(matrix);
    matrix[0][0] = 2 * near / (right - left);
    matrix[1][1] = 2 * near / (top - bottom);
    matrix[2][0] = (right + left) / (right - left);
    matrix[2][1] = (top + bottom) / (top - bottom);
    matrix[2][2] = -(far + near) / (far - near);
    matrix[2][3] = -1;
    matrix[3][2] = -2 * far * near / (far - near);
    matrix[3][3] = 0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            matrix[i][j] *= scale;
}

/* guFrustum begins at 8005D2D0 within this indexed range. */
void func_8005D2D0(u32 *packed, float left, float right,
                  float bottom, float top, float near, float far, float scale)
{
    float matrix[4][4];
    func_8005D1A0(matrix, left, right, bottom, top, near, far, scale);
    func_8005D420(matrix, packed);
}
