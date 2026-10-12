#include "offroad_dma_matching.h"
extern u32 D_8006D9E8[],D_800876B4[],D_800959B0[],D_80096378[],D_800D5310[],D_80096168[];
extern s32 D_8006DA10,D_8008274C,D_800D5920,D_80105D98[],D_800873F0[];
extern s16 D_8006DA14;
extern u32 D_801021FC[];
extern s32 D_8009632C,D_80101B1C,D_800971C8;
extern void func_80048410(u32);
void func_8003149C(void)
{
    DMA_LOCAL(s32, i, "$17")=0;
    u32 *clear=D_800959B0,*dest=D_8006D9E8,*source=D_800876B4;
    DMA_LOCAL(u32 *, remap, "$23");
    DMA_LOCAL(u32 *, ids, "$22");
    DMA_LOCAL(u32 *, flags, "$21");
    s32 *types;
    DMA_LOCAL(s32 *, selected, "$18");
    DMA_LOCAL(u32, offset, "$20");
    DMA_LOCAL(u32 *, order, "$19");
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    do {
        u32 value=*source++;
        i++;
        *dest=value;
        *clear++=0;
        dest++;
    } while(i<4);
    i=0;
    if(D_8006DA10>0) {
        remap=D_80096378;DMA_KEEP(remap);
        ids=D_800876B4;DMA_KEEP(ids);
        flags=D_800959B0;DMA_KEEP(flags);
        types=D_800873F0;DMA_KEEP(types);
        selected=D_80105D98;offset=0;order=D_80096168;
        do {
            DMA_LOCAL(u32 *, mapped, "$16");
            u32 argument;
            DMA_LOCAL(u32, which, "$2")=*order;
            DMA_LOCAL(u32, position, "$4")=D_8008274C;
            DMA_LOCAL(u32 *, output, "$6")=D_8006D9E8;
            DMA_LOCAL(u32, value, "$5");
            DMA_LOCAL(u32, byte_position, "$3");
            DMA_LOCAL(u32 *, destination, "$2");
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(which), "=r"(position), "=r"(output) : "0"(which), "1"(position), "2"(output));
#endif
            which=remap[which];
            DMA_KEEP(which);
            position+=i;
            byte_position=position*4;
            value=ids[which];
            DMA_KEEP(value);
            destination=(u32 *)(byte_position+(unsigned long)output);
            DMA_KEEP(destination);
            *destination=value;
            flags[position]=position|0xB0000000;
            if(D_800D5920) {
                DMA_LOCAL(s32, input_index, "$2")=D_8006DA14;
                DMA_LOCAL(u32 *, input, "$6")=D_801021FC;
                DMA_KEEP(input_index);DMA_KEEP(input);
                if(types[(input[input_index]&0x3C00)>>10]<3) *selected=0;
            }
            if(*selected==1) flags[D_8008274C+i]|=0x40000000;
            mapped=D_800D5310;
            DMA_KEEP(mapped);
            mapped=(u32 *)(offset+(unsigned long)mapped);
            argument=ids[remap[*mapped]];
            DMA_KEEP(argument);
            selected++;offset+=4;
            DMA_KEEP(selected);DMA_KEEP(offset);
            func_80048410(argument+0x9C);
            order++;
            {
                DMA_LOCAL(u32, position_after, "$2")=D_8008274C+i;
                DMA_LOCAL(s32, count_after, "$3")=D_8006DA10;
                DMA_KEEP(count_after);
                i++;
                *mapped=position_after;
                if(i>=count_after) break;
            }
        } while(1);
    }
    D_8009632C=D_8006DA10;
    if(D_8006DA10==2) {D_80101B1C=2;D_800971C8=2;DMA_NOP();}
    else {D_80101B1C=8;D_800971C8=8;}
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
