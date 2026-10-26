/* kmc-flags: -g */
#include "offroad_types.h"

extern void **D_8008182C;
extern s32 D_801038A4;
extern void func_80047458(void *handler);

/* Normalize a six-entry selection, publish it, then dispatch its handler. */
void func_800473C4(s32 index) {
    if (index >= 6) index -= 6;
    D_801038A4 = index;
    func_80047458(D_8008182C[index]);
}
