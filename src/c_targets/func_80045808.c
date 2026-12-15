/* kmc-flags: -g */
#include "offroad_racer.h"

/* Transform packed XYZ triples by the 3x3 part of a row-stride-four matrix. */
void MtxRotateVecs(RacerVec3 *input, float *matrix, RacerVec3 *output, u32 count)
{
    while (count--) {
        output->x = matrix[0] * input->x + matrix[1] * input->y + matrix[2] * input->z;
        output->y = matrix[4] * input->x + matrix[5] * input->y + matrix[6] * input->z;
        output->z = matrix[8] * input->x + matrix[9] * input->y + matrix[10] * input->z;
        input++;
        output++;
    }
}
