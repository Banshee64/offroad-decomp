#include "offroad_types.h"

typedef void (*OffroadStateCallback)(void *context, s32 value);

extern OffroadStateCallback D_8008DF40;
extern void *D_8008DF44;

/* Dispatch a state-transition notification when its optional callback is set. */
void func_8005B570(s32 value)
{
    OffroadStateCallback callback = D_8008DF40;

    if (callback != 0) {
        callback(D_8008DF44, value);
    }
}
