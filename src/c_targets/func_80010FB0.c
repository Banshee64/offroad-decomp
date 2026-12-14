/* kmc-flags: -g */
#include "offroad_types.h"

extern u8 gPadButtonMaps[4][10];
/* volatile: retail stores [1] and reads it back for [0]. */
extern volatile u8 gStickSatMargin[2];
extern u32 gPadViewFlag[];
extern volatile u32 gRaceInputActive; /* volatile, as in RaceStartTask: the store stays last */

/* Reset the four pads' button maps to the defaults, the stick margin to 4 and both
   view flags to 0x400000, and turn race input off. */
void PadInit(void) {
    int i;

    for (i = 0; i < 4; i++) {
        gPadButtonMaps[i][0] = 15;
        gPadButtonMaps[i][1] = 13;
        gPadButtonMaps[i][2] = 2;
        gPadButtonMaps[i][3] = 0;
        gPadButtonMaps[i][4] = 1;
        gPadButtonMaps[i][5] = 6;
        gPadButtonMaps[i][6] = 8;
        gPadButtonMaps[i][7] = 5;
        gPadButtonMaps[i][8] = 7;
        gPadButtonMaps[i][9] = 4;
    }
    gStickSatMargin[1] = 4;
    gPadViewFlag[1] = 0x00400000;
    gPadViewFlag[0] = 0x00400000;
    gStickSatMargin[0] = gStickSatMargin[1];
    gRaceInputActive = 0;
}

/* Adjacent return-only entry; boundary ownership still needs review. */
void func_800110A8(void) {}
