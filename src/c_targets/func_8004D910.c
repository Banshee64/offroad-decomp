/* kmc-flags: -g */
#include "offroad_types.h"

/* Read both controllers, map the d-pad onto the stick and the stick onto the
 * d-pad bits, then translate buttons through D_800827FC. */

typedef struct { u16 source, destination; } ButtonMapping;
typedef struct { u16 button; signed char stick_x; signed char stick_y; u8 errno; } ContPad;
extern ContPad D_80103988[];
extern ButtonMapping D_800827FC[];
extern u8 D_801067D8[];
extern int func_800623F0(void *, void *, int);
extern void func_8005E5B0(void *);

int func_8004D910(int *second) {
    int output[2];
    int i, j;
    func_800623F0(D_801067D8, 0, 1);
    func_8005E5B0(D_80103988);
    for (i = 0; i < 2; i++) {
        output[i] = 0;
        if (D_80103988[i].errno != 8 && D_80103988[i].errno != 4) {
            /* The ROM gives horizontal buttons priority over vertical buttons. */
            if (D_80103988[i].button & 0x100) {
                output[i] = 0x80000;
                D_80103988[i].stick_x = 80;
            } else if (D_80103988[i].button & 0x200) {
                output[i] = 0x40000;
                D_80103988[i].stick_x = -80;
            } else if (D_80103988[i].button & 0x800) {
                output[i] = 0x10000;
                D_80103988[i].stick_y = 80;
            } else if (D_80103988[i].button & 0x400) {
                output[i] = 0x20000;
                D_80103988[i].stick_y = -80;
            } else if (D_80103988[i].stick_x >= 61) {
                /* The ROM tests 61 and 21 (and -60/-20) separately with the same effect. */
                D_80103988[i].button |= 0x100;
            } else if (D_80103988[i].stick_x >= 21) {
                D_80103988[i].button |= 0x100;
            } else if (D_80103988[i].stick_x < -60) {
                D_80103988[i].button |= 0x200;
            } else if (D_80103988[i].stick_x < -20) {
                D_80103988[i].button |= 0x200;
            }
            if (D_80103988[i].stick_y >= 21) {
                D_80103988[i].button |= 0x800;
            } else if (D_80103988[i].stick_y < -20) {
                D_80103988[i].button |= 0x400;
            }
            for (j = 0; j < 14; j++) {
                if (D_800827FC[j].source & D_80103988[i].button)
                    output[i] |= D_800827FC[j].destination;
            }
        }
    }
    *second = output[1];
    return output[0];
}
