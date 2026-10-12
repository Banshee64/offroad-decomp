#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u8 D_80105DA8[];
extern u32 D_8007F964, D_8007F954, D_8007F980, D_8007F96C;
extern u32 *func_80049568(u32 *);
extern void func_80044A50(u32 *), func_80049620(u32 *), func_80028460(u32 *);
typedef union { u32 word; float scalar; } SpawnWord;

void func_800493CC(u32 *description, u32 id)
{
    u32 *source, *object;
#ifdef OFFROAD_HOST_TEST
    SpawnWord *tail;
    u32 first;
    s32 second;
#else
    register SpawnWord *tail __asm__("$17");
    register u32 first __asm__("$3");
    register s32 second __asm__("$4");
#endif
    u32 encoded, flags, initial_flags, value, mask;
    s32 remaining;
    D_80105DA8[id] |= 1;
    source = description + 17;
    remaining = (s32)(description[16] - 1U);
    encoded = (id << 16) | 0x8000;
    if (remaining >= 0) {
    tail = (SpawnWord *)(description + 25);
    do {
        if (!(source[0] & D_8007F964)) {
            object = func_80049568(source);
            initial_flags = object[5];
            object[6] = encoded | ((u32)remaining << 24);
            object[5] = initial_flags & 0xdcffffff;
            object[8] = tail[-6].word;
            object[7] = tail[-5].word;
            first = tail[-4].word;
            mask = D_8007F954;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(first) : "0"(first), "r"(mask));
#endif
            second = first;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(first), "=r"(second) : "0"(first), "1"(second));
#endif
            first &= mask;
            if (first != 0xffff) {
                first = (first << 24) | encoded;
                second >>= 16;
                object[2] = first >> 16;
                if (second >= 0)
                    object[4] = (((u32)second << 24) | encoded) >> 16;
            }
            ((float *)object)[12] = tail[-3].scalar;
            ((float *)object)[13] = tail[-2].scalar;
            ((float *)object)[14] = tail[-1].scalar;
            object[15] = 0;
            value = tail[0].word;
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
        tail += 9;
        source += 9;
    } while (--remaining >= 0);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
