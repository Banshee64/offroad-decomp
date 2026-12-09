/* kmc-flags: -g */
#include "offroad_projection.h"

extern float gFocalLength;
extern double fabs(double);

/* The count argument is an inclusive last index; the sixth output word is untouched. */
void VecTransformProject(float matrix[][4], float **sourceCursor, int last,
                   OffroadProjectedRecord **destinationCursor) {
    float *source = *sourceCursor;
    OffroadProjectedRecord *destination = *destinationCursor;
    float m00 = matrix[0][0], m01 = matrix[0][1], m02 = matrix[0][2];
    float m10 = matrix[1][0], m11 = matrix[1][1], m12 = matrix[1][2];
    float m20 = matrix[2][0], m21 = matrix[2][1], m22 = matrix[2][2];
    float x, y, z, scale;
    int count = last;

    for (; last >= 0; last--) {
        x = source[0];
        y = source[1];
        z = source[2];

        destination->f[0] = x * m00 + y * m01 + z * m02;
        destination->f[1] = x * m10 + y * m11 + z * m12;
        destination->f[2] = x * m20 + y * m21 + z * m22;
        source += 3;
        destination++;
    }
    *sourceCursor = source;
    destination = *destinationCursor;
    last = count;
    /* x, y and z now hold the translation column. */
    x = matrix[0][3];
    y = matrix[1][3];
    z = matrix[2][3];
    scale = gFocalLength;
    for (; last >= 0; last--) {
        float depth = destination->f[2] + z;
        float screenX = destination->f[0] + x;
        float screenY = destination->f[1] + y;
        int negative = screenX < 0.0f;
        float magnitude = fabs(depth);
        float inverse;
        float projectedX, projectedY;
        int halfDepth;

        /* Near-zero depths take their sign from X, not from depth. */
        if (magnitude < 1.0f) {
            depth = 1.0f;
            if (negative) {
                depth = -1.0f;
            }
        }
        inverse = scale / depth;
        halfDepth = (int)depth >> 1;
        destination->i[0] = (int)screenX >> 1;
        projectedX = screenX * inverse;
        destination->i[1] = (int)screenY >> 1;
        projectedY = screenY * inverse;
        if (halfDepth > 32767) {
            halfDepth = 32767;
        }
        destination->i[2] = halfDepth;
        destination->i[3] = (int)projectedX >> 1;
        destination->i[4] = (int)projectedY >> 1;
        destination++;
    }
    *destinationCursor = destination;
}
