#include "offroad_names.h"
extern float RandSigned(void);

/* |RandSigned()|: a random value in [0, 1). */
float RandAbs(void) {
    float value = RandSigned();

    return __builtin_fabsf(value);
}
