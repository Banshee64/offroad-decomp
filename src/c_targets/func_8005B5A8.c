#include "offroad_types.h"

typedef void (*OffroadStateCallback)(void *context, s32 value);

extern OffroadStateCallback D_8008DF40;
extern void *D_8008DF44;

/* Register the optional state-transition callback and its opaque context. */
void func_8005B5A8(OffroadStateCallback callback, void *context)
{
    D_8008DF40 = callback;
    D_8008DF44 = context;
}
