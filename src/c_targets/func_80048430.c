#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

extern s32 D_80082788[], D_800827AC[];
extern u32 *D_8006E124[];
extern void func_8004DFE8(s32, s32), func_8003CD20(s32);
extern u32 func_80040DE8(u32, u32 *);
extern u32 D_801001D8, D_80090430, D_8012C200, D_80103AFC;
extern s32 D_8006DA10;
extern u32 D_801067A4, D_80105978[], D_80103AAC[];
extern u32 D_80096338, D_80094B54, D_800907EC;
extern s32 D_80102058, D_800903E4, D_8012C250, D_8010205C, D_80094A68;
extern u32 D_800D52D4, D_80103BB0, D_8012C348, D_80096A8C;
extern u32 D_801001AC[], D_801001BC[], D_800CF60C[], D_8010389C[];
extern u32 D_8012C368[], D_80103AD8[], D_8009713C[], D_80096A48[];
extern u32 D_80102320, D_80102324, D_801021C4, D_80102284;
extern s32 D_800969B0;
extern u32 *D_80102060;
extern u32 D_80101F90[], D_800D5520[];

void func_80048430(s32 selection)
{
    u32 *description;
#ifdef OFFROAD_HOST_TEST
    u32 *assets;
#else
    register u32 *assets __asm__("$16");
#endif
    u32 remaining;
    u32 base, shared, field4, v4, v5, v6, v7, v8, v9, v10;
    s32 size, negative, i, j, count, resource, last;
#ifdef OFFROAD_HOST_TEST
    s32 words;
#else
    register s32 words __asm__("$3");
#endif
    u32 first, second, field15, field16;
    resource = D_80082788[selection];
    description = D_8006E124[selection];
    if (resource != -1)
        func_8004DFE8(resource, 0);
    func_8004DFE8(D_800827AC[selection], 0);
    assets = (u32 *)(unsigned long)description[1];
    remaining = *assets++;
    while (remaining != 0) {
        u32 id = *assets;
        u32 *destination = &D_801001D8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(id), "=r"(destination) : "0"(id), "1"(destination));
#endif
        assets++;
        remaining--;
        D_80090430 = func_80040DE8(id, destination);
    }
    remaining = *assets++;
    while (remaining != 0) {
        u32 id = *assets;
        u32 *destination = &D_801001D8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(id), "=r"(destination) : "0"(id), "1"(destination));
#endif
        assets++;
        remaining--;
        D_80090430 = func_80040DE8(id, destination);
    }
    first = description[2];
    second = description[3];
    count = D_8006DA10;
    D_8012C200 = first;
    D_80103AFC = second;
    for (i = 0; i < count; i++) {
        D_80103AAC[i] = D_801067A4;
        D_80105978[i] = D_801067A4;
    }
    j = 0;
    base = D_80103AFC;
    field4 = description[4];
    v4 = description[5];
    v5 = description[6];
    v6 = description[7];
    size = description[8];
    v7 = description[9];
    v8 = description[10];
    v9 = description[11];
    v10 = description[12];
    D_80096338 = field4;
    negative = (s32)(0U - (u32)size);
    D_800903E4 = size;
    D_8012C250 = negative;
    D_80094B54 = v4;
    D_80102058 = v5;
    D_800907EC = v6;
    D_8010205C = size >> 1;
    D_80094A68 = negative >> 1;
    D_800D52D4 = v7;
    D_80103BB0 = v8;
    D_8012C348 = v9;
    D_80096A8C = v10;
    do {
        shared = description[11];
        D_800CF60C[j] = shared;
        D_8010389C[j] = shared;
        D_8012C368[j] = shared;
        shared = base + (description[11] << 4);
        D_80103AD8[j] = shared;
        D_8009713C[j] = shared;
        D_80096A48[j] = shared;
        D_801001AC[j] = 0;
        D_801001BC[j] = 0;
    } while (++j < 2);
    D_80102320 = description[13];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    D_80102324 = description[14];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    field15 = ((volatile u32 *)description)[15];
    field16 = ((volatile u32 *)description)[16];
    words = ((volatile u32 *)description)[17];
    D_80102060 = description + 18;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(words) : "0"(words) : "memory");
#endif
    D_800969B0 = words;
    words >>= 5;
    D_801021C4 = field15;
    D_80102284 = field16;
    for (remaining = 0; (s32)remaining < words; remaining++)
        D_80101F90[remaining] = 0;
    last = D_80102058;
    for (remaining = 0; (s32)remaining < last; remaining++)
        D_800D5520[remaining] = description[18 + remaining];
    func_8003CD20(selection);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
