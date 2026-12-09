#include "offroad_names.h"
extern float RandSigned(void);

float RandAbs(void) {
    float value = RandSigned();

    return __builtin_fabsf(value);
}
