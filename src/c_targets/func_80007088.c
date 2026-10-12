#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
/* Only the observed 44-byte copy extent is described here, not field meanings. */
typedef struct {u32 words[11];} RuntimeViewRecord;
extern u32 D_80097128,D_80096178,D_80096A50[],D_801001F4,D_8006D0A0;
extern u32 D_80094A70[],D_80105F18;
extern volatile u32 D_80100100,D_801067C4;
extern u32 D_80096170,D_80097174,D_8010227C;
extern RuntimeViewRecord D_80094A08,D_8006C398,D_80102288,D_8006C20C,D_8015E698;
extern void func_80004644(RuntimeViewRecord *),func_80048F2C(void),func_800059BC(void),func_80005D58(void),func_80004420(void);
extern u32 *func_80043E28(u32,u32);
void func_80007088(void)
{
    u32 selected=D_80096A50[D_80097128];
    u32 mode=D_80096178;
    u32 *task;
    DMA_LOCAL(u32,address,"$2");
    D_801001F4=0;D_8006D0A0=0;
    address=(u32)(unsigned long)D_80094A70;
    D_80100100=address;
    D_801067C4=0;D_80105F18=selected;
    switch((s32)(mode-1)){
    case 0:
        D_80096170=0;D_80097174=0;D_8010227C=6;
        D_80094A08=D_8006C398;D_80102288=D_8006C398;
        break;
    case 1:case 2:
        D_8010227C=9;D_80102288=D_8006C20C;
        break;
    }
    D_8015E698=D_80102288;
    func_80004644(&D_80102288);
    func_80048F2C();func_800059BC();func_80005D58();
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    task=func_80043E28((u32)(unsigned long)func_80004420,0x8C00);
    task[5]=0;
}
