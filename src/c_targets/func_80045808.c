/* kmc-flags: -g */
#include "offroad_types.h"

/* Transform packed XYZ triples by the 3x3 part of a row-stride-four matrix. */
void func_80045808(float *input, float *matrix, float *output, u32 count)
{
    while (count--) {
        output[0] = matrix[0] * input[0] + matrix[1] * input[1] + matrix[2] * input[2];
        output[1] = matrix[4] * input[0] + matrix[5] * input[1] + matrix[6] * input[2];
        output[2] = matrix[8] * input[0] + matrix[9] * input[1] + matrix[10] * input[2];
        input += 3;
        output += 3;
    }
}
