#include "offroad_scheduler_matching.h"

extern u32 D_800903D0[], D_8006D080;
extern int D_8006D084;
extern int D_80082748, D_80082740, D_8008273C, D_80082744;
extern int func_80011A1C(u32, u32, u32);
extern void func_800476BC(int);

#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

/* Ordered rising-combination controls; counter gameplay roles are unconfirmed. */
void func_80011A3C(void) {
    u32 changed;
    if (!D_8006D084) goto done;
    changed = D_800903D0[0] ^ D_8006D080;
    if (func_80011A1C(changed, D_800903D0[0], 0xA) == 1 && D_80082748 < 20) {
        D_80082748 += 5;
        goto notify;
    }
    if (func_80011A1C(changed, D_800903D0[0], 0x2008) == 1 && D_80082740 < 10) {
        D_80082740 += 2;
        goto notify;
    }
    if (func_80011A1C(changed, D_800903D0[0], 0x108) == 1 && D_8008273C < 9) {
        D_8008273C++;
        goto notify;
    }
    if (func_80011A1C(changed, D_800903D0[0], 0x8002) == 1 && D_80082744 < 20) {
        D_80082744 += 5;
        goto notify;
    }
    if (func_80011A1C(changed, D_800903D0[0], 0x102) != 1) goto history;
    D_8006D084 = 0;
notify:
    func_800476BC(0x447);
history:
    D_8006D080 = D_800903D0[0];
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move\n\tnop\n\tnop\n\tnop");
#endif
