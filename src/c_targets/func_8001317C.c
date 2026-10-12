#include "offroad_scheduler_matching.h"

/* Snapshot all four columns of the right operand before writing the product. */
void func_8001317C(float left[][4], float right[][4], float output[][4]) {
    float saved[3][4];
    int row, column;
    for (row = 0; row < 3; row++)
        for (column = 0; column < 4; column++)
            saved[row][column] = right[row][column];
    for (row = 0; row < 3; row++) {
        float x = left[row][0], y = left[row][1], z = left[row][2];
        for (column = 0; column < 4; column++)
            output[row][column] = (x * saved[0][column] + y * saved[1][column]) +
                                  z * saved[2][column];
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
