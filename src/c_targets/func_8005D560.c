#include "offroad_names.h"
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
