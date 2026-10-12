#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_801067B4,D_800904BC,D_800928E0,D_800907E4,D_80105D84,D_80096A78;
extern u32 D_801BE768[],D_800CF618[],D_801ACC30[],D_80095F90[],D_801E4060[],D_801067A8[];
extern u32 D_80096350[],D_80105FD0[],D_8015E674[],D_80095F80[],D_8009717C[];
extern u32 D_800970E8,D_8012C254,D_80096A98,D_80090434,D_8009628C;
extern u32 D_800D5324,D_800903D8,D_80103A60,D_80103898,D_8015E634,D_80103BE8;
extern u32 D_80097130,D_800963AC,D_8006E770,D_8006E774,D_80092938;
extern u16 D_80102208;
extern u32 func_80040DE8(u32 *,u32 *);
extern void func_80038040(void);
/* Load paired asset outputs, then reset runtime lists, counters, and serial. */
void func_80037EA0(void)
{
    DMA_LOCAL(s32,i,"$3");
    unsigned long address;
    DMA_LOCAL(u32 *,a,"$4");
    DMA_LOCAL(u32 *,b,"$5");
    DMA_LOCAL(u32 *,c,"$6");
    DMA_LOCAL(u32 *,d,"$7");
    D_801067B4=0;D_800904BC=0;
    D_800928E0=func_80040DE8(D_801BE768,D_800CF618);
    D_800907E4=func_80040DE8(D_801ACC30,D_80095F90);
    func_80038040();
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    i=3;
    if(D_80105D84) {
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
        D_80096A78=func_80040DE8(D_801E4060,D_801067A8);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set move");
#endif
        i=3;
    }
    /* Integer traversal avoids forming a C pointer before the array on exit. */
    address=(unsigned long)(D_80096350+3);
    do { *(u32 *)address=0; i--; address-=sizeof(u32); } while(i>=0);
    i=0;
    d=D_80105FD0;c=D_8015E674;b=D_80095F80;a=D_8009717C;
    D_800970E8=16;D_8012C254=0;D_80096A98=0;D_80090434=15;D_8009628C=0;
    do{*a=0;*b=0;*c=0;*d=0;d++;c++;b++;i++;a++;}while(i<2);
    D_800D5324=0;D_800903D8=0;D_80103A60=0;D_80103898=30;D_8015E634=0;
    D_80103BE8=0;D_80097130=0;D_800963AC=0;D_8006E770=0;D_8006E774=0;
    D_80092938=0;D_80102208=0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
