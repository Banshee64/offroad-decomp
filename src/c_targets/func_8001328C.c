/* kmc-flags: -g */
#include "offroad_projection.h"

/* Put a wheel part at its body-frame position (x, y from the wheel record, z =
   height) in matrix, multiply into gModelViewMtx as gPartMtx and project 24
   (mode 0) or 4 (mode 1) vertices through the gXformCursor dst/src pair. */
void ObjXformWheel(float height, float *incomingPosition, float incomingMatrix[][4],
                   int unusedBody, int unusedViewMtx, int mode) {
    float *source;
    OffroadProjectedRecord *record;
    float x, y, z, first, second;
    int last;
    float (*matrix)[4];

    record = (OffroadProjectedRecord *)incomingPosition;
    first = record->f[0];
    matrix = incomingMatrix;
    if (!mode) second = record->f[1];
    else second = record->f[4];
    x = -first;
    matrix[0][3] = first;
    matrix[1][3] = second;
    matrix[2][3] = height;
    if (!mode) {
        second = record->f[4];
        y = -second;
    } else {
        y = -second;
    }
    z = -height;
    matrix[0][3] = matrix[0][0] * x + matrix[0][1] * y + matrix[0][2] * z + matrix[0][3];
    matrix[1][3] = matrix[1][0] * x + matrix[1][1] * y + matrix[1][2] * z + matrix[1][3];
    matrix[2][3] = matrix[2][0] * x + matrix[2][1] * y + matrix[2][2] * z + matrix[2][3];
    MtxMulRot34(gModelViewMtx, matrix, gPartMtx);
    gPartMtx[0][3] += gModelViewMtx[0][3];
    gPartMtx[1][3] += gModelViewMtx[1][3];
    gPartMtx[2][3] += gModelViewMtx[2][3];
    last = mode ? 3 : 23;
    record = gXformCursor;
    source = gXformSrcCursor;
    VecTransformProject(gPartMtx, &source, last, &record);
    gXformSrcCursor = source;
    gXformCursor = record;
}
