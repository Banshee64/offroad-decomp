#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#define LOCAL(type, name, reg) register type name __asm__(reg)
#else
#define LOCAL(type, name, reg) type name
#endif
extern s32 D_8006DA10;
extern float *D_80105F18[];
extern u32 *D_80096A48[], *D_8015E5CC;
extern s32 D_80105978[];
extern s32 func_8004904C(u32 *, s32, s32);
extern void func_80048A50(u32 *, s32, s32);
extern void func_80048B88(void), func_80048C14(void);

void func_80048F2C(void)
{
    LOCAL(s32, i, "$16");
    s32 result, x, z;
    i = 0;
    if (i < D_8006DA10) {
      LOCAL(float **, outer_objects, "$20") = D_80105F18;
      LOCAL(u32 **, outer_records, "$19") = D_80096A48;
      do {
        LOCAL(u32 **, records, "$17") = outer_records;
        LOCAL(float **, objects, "$18") = outer_objects;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(records), "=r"(objects)
                         : "0"(records), "1"(objects));
#endif
        /* The selector takes one step; retry with freshly loaded object coordinates. */
        do {
            float *object = *objects;
            float fx = object[12], fz = object[14];
            u32 *record;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=f"(fx), "=f"(fz), "=r"(records)
                             : "0"(fx), "1"(fz), "2"(records));
#endif
            record = *records;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=f"(fx), "=f"(fz), "=r"(record)
                             : "0"(fx), "1"(fz), "2"(record));
#endif
            x = (s32)fx;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("nop" : "=r"(x) : "0"(x));
#endif
            z = (s32)fz;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("nop" : "=r"(z) : "0"(z));
#endif
            result = func_8004904C(record, x, z);
            *records = D_8015E5CC;
        } while (result);
        outer_objects++;
        i++;
        outer_records++;
      } while (i < D_8006DA10);
    }
    i = 0;
    if (i < D_8006DA10) {
        LOCAL(s32 *, modes, "$18") = D_80105978;
        LOCAL(u32 **, records, "$17") = D_80096A48;
        do {
            LOCAL(u32 *, record, "$4") = *records;
            LOCAL(s32, mode, "$6") = *modes;
            LOCAL(s32, slot, "$5") = i;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(record), "=r"(mode), "=r"(slot)
                             : "0"(record), "1"(mode), "2"(slot));
#endif
            modes++;
            func_80048A50(record, slot, mode);
            i++;
            records++;
        } while (i < D_8006DA10);
    }
    func_80048B88();
    func_80048C14();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
