#include "offroad_types.h"
extern u32 *func_80044510(u32 *);
extern volatile u32 D_801001D8, D_8012C200, D_80090430;
u32 *func_80049568(u32 *description)
{
    u32 *object = func_80044510(description);
#ifdef OFFROAD_HOST_TEST
    u32 context, resource;
#else
    register u32 context __asm__("$2"), resource __asm__("$3");
#endif
    u32 data, flags;
    context = D_801001D8;
    data = D_8012C200;
    flags = ((volatile u32 *)object)[5];
    resource = D_80090430;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(context), "=r"(resource) : "0"(context), "1"(resource));
#endif
    object[20] = context;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(flags & 0x23000000));
#endif
    object[18] = data;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    object[19] = resource;
    if (flags & 0x23000000)
        object[5] = flags & 0xdcffffff;
    return object;
}
