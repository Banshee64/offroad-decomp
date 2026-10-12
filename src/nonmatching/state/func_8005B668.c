#include "offroad_types.h"

extern s32 D_8008DF3C;
extern void *D_8008DF48;
extern void func_8005746C(void *worker);

/* Release the state-transition hold; one release also flushes its worker. */
void func_8005B668(void)
{
    register s32 hold __asm__("$2");
    register s32 one __asm__("$1");
    register s32 next __asm__("$14");

    hold = D_8008DF3C;
    one = 1;

    if (hold == one) {
        func_8005746C(D_8008DF48);
        hold = D_8008DF3C;
#ifndef OFFROAD_HOST_TEST
        /* The reload must settle before testing the post-callback hold count. */
        __asm__ volatile("nop" : "=r"(hold) : "0"(hold));
#endif
    }
    if (hold > 0) {
        next = hold - 1;
        D_8008DF3C = next;
    }
}
