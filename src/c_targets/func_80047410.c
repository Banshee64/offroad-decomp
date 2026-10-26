/* kmc-flags: -g */
#include "offroad_types.h"

extern void **D_8008182C;
extern u8 D_800D5927;
extern void func_80047A08(void *handler, u8 mode);

/* Normalize a six-entry selection and dispatch it with the active mode. */
void func_80047410(s32 index) {
    void **table;
    u8 mode;
    void *handler;
    if (index >= 6) index -= 6;
    table = D_8008182C;
    mode = D_800D5927;
    handler = table[index];
    func_80047A08(handler, mode);
}
