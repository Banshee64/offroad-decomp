/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_8009714C;
extern void func_800404C4(void *context);

/* Alternate scan stride for the shared context-processing helper. */
void func_80040498(void *context) {
    D_8009714C = 0x18;
    func_800404C4(context);
}

