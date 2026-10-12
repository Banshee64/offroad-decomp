/* Expand six bounds to eight corners, transform them, and select lowest Y. */
#include "offroad_dma_matching.h"
extern float *D_8007F87C;
extern float *D_8007F880;
extern float D_8006EDC0;
float *func_8004C190(float *bounds, float *matrix)
{
    DMA_LOCAL(float *, corners, "$2") = D_8007F87C;
    float minimum = D_8006EDC0;
    DMA_LOCAL(float *, lowest, "$7");
    DMA_LOCAL(float *, out, "$4");
    DMA_LOCAL(float *, point, "$3");
    DMA_LOCAL(s32, i, "$6");
    corners[0] = bounds[1];
    corners[1] = bounds[2];
    corners[2] = bounds[3];
    corners[3] = bounds[4];
    corners[4] = bounds[2];
    corners[5] = bounds[3];
    corners[6] = bounds[4];
    corners[7] = bounds[2];
    corners[8] = bounds[6];
    corners[9] = bounds[1];
    corners[10] = bounds[2];
    corners[11] = bounds[6];
    corners[12] = bounds[1];
    corners[13] = bounds[5];
    corners[14] = bounds[3];
    corners[15] = bounds[4];
    corners[16] = bounds[5];
    corners[17] = bounds[3];
    corners[18] = bounds[4];
    corners[19] = bounds[5];
    corners[20] = bounds[6];
    corners[21] = bounds[1];
    i = 0;
    corners[22] = bounds[5];
    point = corners;
    point[23] = bounds[6];
    lowest = D_8007F880;
    out = lowest;
    for (; i < 8; i++) {
        out[0] = (point[0] * matrix[0] + point[1] * matrix[1]) + point[2] * matrix[2];
        out[1] = (point[0] * matrix[4] + point[1] * matrix[5]) + point[2] * matrix[6];
        out[2] = (point[0] * matrix[8] + point[1] * matrix[9]) + point[2] * matrix[10];
        if (out[1] < minimum) {
            minimum = out[1];
            lowest = out;
        }
        DMA_KEEP(out);
        out += 3;
        DMA_KEEP(point);
        point += 3;
    }
    return lowest;
}
