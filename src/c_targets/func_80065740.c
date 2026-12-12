#include "offroad_names.h"
int alFxParam(int *target, int selector, int value) {
    if (selector == 1) {
        *target = value;
    }
    return 0;
}
