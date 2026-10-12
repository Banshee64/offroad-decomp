#include "offroad_dma_matching.h"
extern volatile s32 D_8006EC20;
extern s32 D_8006D0A0, D_80102278, D_801033E0;
extern u32 D_80100130;
extern char D_80087970[], D_80087978[], D_80087984[];
extern char D_8008798C[], D_80087994[], D_80087998[];
extern void func_8002FB10(s32), func_8002FDD0(s32, s32, const char *);

void func_80041D4C(s32 mode)
{
    s32 pause = D_8006EC20;
    if ((pause == 0) | (pause < 0)) goto done;
    func_8002FB10(0);
    {
        u32 flags = D_80100130;
        D_801033E0 = 0;
        D_80100130 = flags | 4;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    if (mode) {
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set move");
#endif
        if (D_8006D0A0 == D_8006EC20 - 1) goto done;
    }
    switch (D_80102278) {
    case 0:
        func_8002FDD0(256, 170, D_80087970);
        D_801033E0 = 32;
        func_8002FDD0(256, 200, D_80087978);
        D_801033E0 = 0;
        func_8002FDD0(256, 230, D_80087984);
        break;
    case 1:
        func_8002FDD0(256, 170, D_80087970);
        D_801033E0 = 0;
        func_8002FDD0(256, 200, D_80087978);
        D_801033E0 = 32;
        func_8002FDD0(256, 230, D_80087984);
        break;
    case 2:
        func_8002FDD0(256, 170, D_8008798C);
        D_801033E0 = 32;
        func_8002FDD0(256, 200, D_80087994);
        D_801033E0 = 0;
        func_8002FDD0(256, 230, D_80087998);
        break;
    case 3:
        func_8002FDD0(256, 170, D_8008798C);
        D_801033E0 = 0;
        func_8002FDD0(256, 200, D_80087994);
        D_801033E0 = 32;
        func_8002FDD0(256, 230, D_80087998);
        break;
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
