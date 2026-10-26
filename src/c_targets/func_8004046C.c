/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_8009714C;
extern void func_800404C4(void *context);

/* Configure the scan stride used by the shared context-processing helper. */
void func_8004046C(void *context) {
    D_8009714C = 0x1C;
    func_800404C4(context);
}

