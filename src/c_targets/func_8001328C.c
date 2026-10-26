/* kmc-flags: -g */
#include "offroad_projection.h"

void func_8001328C(float height, float *incomingPosition, float incomingMatrix[][4],
                   int unused_a, int unused_b, int mode) {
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
    func_8001317C(D_80103BB8, matrix, D_80102070);
    D_80102070[0][3] += D_80103BB8[0][3];
    D_80102070[1][3] += D_80103BB8[1][3];
    D_80102070[2][3] += D_80103BB8[2][3];
    last = mode ? 3 : 23;
    record = D_8007F7D0;
    source = D_8007F7D4;
    func_80017370(D_80102070, &source, last, &record);
    D_8007F7D4 = source;
    D_8007F7D0 = record;
}
