#include "offroad_scheduler_matching.h"

typedef struct { u16 source, destination; } ButtonMapping;
extern u16 D_80103988[];
extern signed char D_8010398A[], D_8010398B[];
extern u8 D_8010398C[];
extern ButtonMapping D_800827FC[];
extern u8 D_801067D8[];
extern int func_800623F0(void *, void *, int);
extern void func_8005E5B0(void *);

#ifdef OFFROAD_HOST_TEST
#define INPUT_REG(type, name, reg) type name
#define INPUT_STORE_BARRIER() ((void)0)
#define INPUT_VALUE(value) ((void)0)
#else
#define INPUT_REG(type, name, reg) register type name __asm__(reg)
#define INPUT_STORE_BARRIER() __asm__ volatile("nop" : : : "memory")
#define INPUT_VALUE(value) __asm__("" : "=r"(value) : "0"(value))
#endif

int func_8004D910(int *second) {
    int output[2];
    INPUT_REG(int *, out, "$7");
    INPUT_REG(int, offset, "$5");
    INPUT_REG(int *, end, "$11");
    INPUT_REG(int, positive, "$10");
    INPUT_REG(int, negative, "$9");
    INPUT_REG(int, right_flag, "$12");
    INPUT_REG(void *, buffer, "$4");
    func_800623F0(D_801067D8, 0, 1);
    buffer = D_80103988;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(buffer));
#endif
    func_8005E5B0(buffer);
    right_flag = 0x80000;
    positive = 80;
    negative = -80;
    out = output;
    offset = 0;
    end = output + 2;
    do {
        unsigned buttons;
        int x, y, j;
        INPUT_REG(int, flag, "$2");
#ifndef OFFROAD_HOST_TEST
        /* Keep the observed byte-offset addressing rather than pointer induction. */
        __asm__("" : "=r"(offset) : "0"(offset));
#endif
#define BUTTONS (*(u16 *)((u8 *)D_80103988 + offset))
#define X D_8010398A[offset]
#define Y D_8010398B[offset]
        *out = 0;
        if (D_8010398C[offset] != 8 && D_8010398C[offset] != 4) {
            buttons = BUTTONS;
            /* The ROM gives horizontal buttons priority over vertical buttons. */
            if (buttons & 0x100) {
                *out = right_flag;
                X = positive;
                INPUT_STORE_BARRIER();
            } else if (buttons & 0x200) {
                flag = 0x40000;
                INPUT_VALUE(flag);
                *out = flag;
                X = negative;
                INPUT_STORE_BARRIER();
            } else if (buttons & 0x800) {
                flag = 0x10000;
                INPUT_VALUE(flag);
                *out = flag;
                Y = positive;
                INPUT_STORE_BARRIER();
            } else if (buttons & 0x400) {
                flag = 0x20000;
                INPUT_VALUE(flag);
                *out = flag;
                Y = negative;
                INPUT_STORE_BARRIER();
            } else {
                x = X;
                if (x >= 61) BUTTONS = buttons | 0x100;
                else if (x >= 21) BUTTONS = buttons | 0x100;
                else if (x < -60) BUTTONS = buttons | 0x200;
                else if (x < -20) BUTTONS = buttons | 0x200;
            }
            y = Y;
            if (y >= 21) BUTTONS |= 0x800;
            else if (y < -20) BUTTONS |= 0x400;
            {
                INPUT_REG(int, mapping_offset, "$8");
                INPUT_REG(int *, mapping_out, "$6");
                mapping_offset = offset;
                mapping_out = out;
                INPUT_VALUE(mapping_offset);
                INPUT_VALUE(mapping_out);
                for (j = 0; j < 14; j++) {
                    if (D_800827FC[j].source & *(u16 *)((u8 *)D_80103988 + mapping_offset))
                        *mapping_out |= D_800827FC[j].destination;
                }
            }
        }
        out++;
        offset += 6;
    } while ((long)out < (long)end);
#undef BUTTONS
#undef X
#undef Y
    *second = output[1];
    {
        SCHEDULER_RESULT(int, result) = output[0];
        SCHEDULER_RETURN_BARRIER(result);
        return result;
    }
}
SCHEDULER_RETURN_TAIL();
