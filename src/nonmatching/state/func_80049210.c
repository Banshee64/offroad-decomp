#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_80082780, D_8007F954, D_8008708C[], D_8007F980, D_8007F96C;
extern u32 *func_80049568(u32 *);
extern void func_80044A50(u32 *), func_80049620(u32 *), func_80028460(u32 *);

void func_80049210(u32 *cursor)
{
    u32 *description, *object;
    u32 flags, mask;
    SCHEDULER_RESULT(u32, value);
    s32 remaining;
#ifdef OFFROAD_HOST_TEST
    u32 first;
    s32 second;
#else
    register u32 first __asm__("$3");
    register s32 second __asm__("$4");
#endif
    first = *cursor++;
    if (first != 0) {
        remaining = (s32)(first - 1U);
        description = (u32 *)(unsigned long)*cursor++;
        if (remaining >= 0) {
            do {
                if (!D_80082780 && D_8008708C[description[3] & D_8007F954]) {
                    cursor++;
                } else {
                    object = func_80049568(description);
                    object[6] = *cursor;
                    object[8] = description[2];
                    object[7] = description[3];
                    first = description[4];
                    mask = D_8007F954;
#ifndef OFFROAD_HOST_TEST
                    __asm__ volatile("" : "=r"(first) : "0"(first), "r"(mask));
#endif
                    second = first;
#ifndef OFFROAD_HOST_TEST
                    __asm__ volatile("" : "=r"(first), "=r"(second) : "0"(first), "1"(second));
#endif
                    first &= mask;
                    cursor++;
                    if (first != 0xffff) {
                        value = object[6];
                        first <<= 24;
#ifndef OFFROAD_HOST_TEST
                        __asm__ volatile("" : "=r"(first) : "0"(first), "r"(value));
#endif
                        second >>= 16;
                        first |= value & 0x00ff8000;
                        object[2] = first >> 16;
                        if (second >= 0) {
                            value = object[6];
#ifndef OFFROAD_HOST_TEST
                            __asm__ volatile("" : "=r"(value) : "0"(value));
#endif
                            second = (s32)((u32)second << 24);
#ifndef OFFROAD_HOST_TEST
                            __asm__ volatile("" : "=r"(second) : "0"(second));
#endif
                            first = (u32)second | (value & 0x00ff8000);
                            value = first >> 16;
#ifndef OFFROAD_HOST_TEST
                            __asm__ volatile("" : "=r"(value) : "0"(value));
#endif
                            object[4] = value;
                        }
                    }
                    ((float *)object)[12] = ((float *)description)[5];
                    ((float *)object)[13] = ((float *)description)[6];
                    ((float *)object)[14] = ((float *)description)[7];
                    object[15] = 0;
                    value = description[8];
                    object[17] = 0;
                    object[16] = value;
                    func_80044A50(object);
                    flags = object[5];
                    if (!(flags & 0x1000) && (flags & D_8007F980)) {
                        func_80049620(object);
                        flags = object[5];
                    }
                    if (flags & D_8007F96C)
                        func_80028460(object);
                }
                description = (u32 *)(unsigned long)*cursor++;
            } while (--remaining >= 0);
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
