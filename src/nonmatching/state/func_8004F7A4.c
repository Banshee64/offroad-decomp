#include "offroad_types.h"
extern u8 D_800CF5F0[];
extern void (*volatile D_80088390)(void);
extern s32 func_800623F0(void *, void *, s32);
void func_8004F7A4(void *argument)
{
    (void)argument;
    for (;;) {
        void (*callback)(void);
        func_800623F0(D_800CF5F0, 0, 1);
        callback = D_80088390;
        if (callback) {
            callback();
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
        }
    }
}
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
