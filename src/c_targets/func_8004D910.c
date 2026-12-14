/* kmc-flags: -g */
#include "offroad_race.h"
#include "offroad_audio.h"

/* Read both controllers, map the d-pad onto the stick and the stick onto the
 * d-pad bits, then translate buttons through gPadButtonRemap. */

extern RacePad gContPads[];
extern RaceButtonRemap gPadButtonRemap[];
extern u8 gSiQueue[];
extern int osRecvMesg(void *, void *, int);
extern void osContGetReadData(void *);

int PadRead(int *second) {
    int output[2];
    int i, j;
    osRecvMesg(gSiQueue, 0, 1);
    osContGetReadData(gContPads);
    for (i = 0; i < 2; i++) {
        output[i] = 0;
        if (gContPads[i].errnum != 8 && gContPads[i].errnum != 4) {
            /* The ROM gives horizontal buttons priority over vertical buttons. */
            if (gContPads[i].button & 0x100) {
                output[i] = 0x80000;
                gContPads[i].stick_x = 80;
            } else if (gContPads[i].button & 0x200) {
                output[i] = 0x40000;
                gContPads[i].stick_x = -80;
            } else if (gContPads[i].button & 0x800) {
                output[i] = 0x10000;
                gContPads[i].stick_y = 80;
            } else if (gContPads[i].button & 0x400) {
                output[i] = 0x20000;
                gContPads[i].stick_y = -80;
            } else if (gContPads[i].stick_x >= 61) {
                /* The ROM tests 61 and 21 (and -60/-20) separately with the same effect. */
                gContPads[i].button |= 0x100;
            } else if (gContPads[i].stick_x >= 21) {
                gContPads[i].button |= 0x100;
            } else if (gContPads[i].stick_x < -60) {
                gContPads[i].button |= 0x200;
            } else if (gContPads[i].stick_x < -20) {
                gContPads[i].button |= 0x200;
            }
            if (gContPads[i].stick_y >= 21) {
                gContPads[i].button |= 0x800;
            } else if (gContPads[i].stick_y < -20) {
                gContPads[i].button |= 0x400;
            }
            for (j = 0; j < 14; j++) {
                if (gPadButtonRemap[j].source & gContPads[i].button)
                    output[i] |= gPadButtonRemap[j].destination;
            }
        }
    }
    *second = output[1];
    return output[0];
}
