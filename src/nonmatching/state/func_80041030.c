#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

extern void func_8004F148(void), func_80041918(void);
extern void func_8004FBC0(void (*callback)(void));
extern volatile s32 D_801001CC;
extern u8 D_8006D710[];
extern void func_8004DFD0(void *, s32);
extern void func_80041004(void), func_80010FB0(void), func_80043C50(void);
extern void func_80048350(void), func_80045940(void), func_80046D80(void);
extern void func_80046EB0(void), func_80030E50(void), func_80044450(void);
extern void func_800078D4(void), func_8004D700(void), func_80032630(void);
extern void func_80043E28(void (*callback)(void), u32 flags);
extern void func_80041118(void);
extern s32 D_8006DA10, D_8006EC14, D_8012C350;

void func_80041030(void)
{
    func_8004F148();
    func_8004FBC0(func_80041918);
    while (D_801001CC < 5) {}
    D_801001CC = 0;
    func_8004DFD0(D_8006D710, 41);
    func_80041004();
    func_80010FB0();
    func_80043C50();
    func_80048350();
    func_80045940();
    func_80046D80();
    func_80046EB0();
    func_80030E50();
    D_8006DA10 = 1;
    func_80044450();
    func_800078D4();
    func_8004D700();
    func_80043E28(func_80032630, 0xD000);
    D_8012C350 = D_8006EC14;
    func_80041118();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
