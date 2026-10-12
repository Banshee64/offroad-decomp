#include "offroad_types.h"

typedef void (*OffroadStateCallback)(void *context, s32 value);

extern OffroadStateCallback D_8008DF40;
extern void *D_8008DF44;

/* Register the optional state-transition callback and its opaque context. */
void func_8005B5A8(OffroadStateCallback callback, void *context)
{
#ifdef OFFROAD_HOST_TEST
    D_8008DF40 = callback;
    D_8008DF44 = context;
#else
    register u32 base __asm__("$1");

    __asm__ volatile("lui %0, 0x8009" : "=r"(base));
    *(OffroadStateCallback *)(base - 0x20C0) = callback;
    __asm__ volatile("lui %0, 0x8009" : "=r"(base));
    *(void **)(base - 0x20BC) = context;
#endif
}
