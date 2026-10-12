#include "offroad_types.h"

extern u16 *D_80085E14;
extern u32 func_80061D00(void);
extern void func_80061D20(u32 mask);

/* osViBlack: update the next VI context while interrupts are disabled. */
void func_8005E400(u8 active) {
    u32 mask = func_80061D00();
    if (active)
        *D_80085E14 |= 0x20;
    else
        *D_80085E14 &= ~0x20;
    func_80061D20(mask);
}
