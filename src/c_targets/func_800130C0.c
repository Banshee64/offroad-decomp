#include "offroad_scheduler_matching.h"

/* Snapshot the right operand before writing the three-column product. */
void func_800130C0(float left[][4], float right[][4], float output[][4]) {
    float saved[3][3];
    int row, column;
    for (row = 0; row < 3; row++)
        for (column = 0; column < 3; column++)
            saved[row][column] = right[row][column];
    for (row = 0; row < 3; row++) {
        float x = left[row][0], y = left[row][1], z = left[row][2];
        for (column = 0; column < 3; column++)
            output[row][column] = (x * saved[0][column] + y * saved[1][column]) +
                                  z * saved[2][column];
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
