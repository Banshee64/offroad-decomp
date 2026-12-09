/* kmc-flags: -g */
#include "offroad_names.h"
extern float RandSignedA(void);

/* |RandSignedA()|, like RandAbs for RandSigned. */
float RandAbsA(void)
{
    float value = RandSignedA();

    return __builtin_fabsf(value);
}
