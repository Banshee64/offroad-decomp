/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_camera.h"
#include "offroad_race.h"

/* Reset the four pads' button maps to the defaults, the stick margin to 4 and both
   view flags to 0x400000, and turn race input off. */
void PadInit(void) {
    int i;

    for (i = 0; i < 4; i++) {
        gPadButtonMaps[i].steer[0] = 15;
        gPadButtonMaps[i].steer[1] = 13;
        gPadButtonMaps[i].accel = 2;
        gPadButtonMaps[i].brake = 0;
        gPadButtonMaps[i].shiftUp = 1;
        gPadButtonMaps[i].shiftDown = 6;
        gPadButtonMaps[i].nitro = 8;
        gPadButtonMaps[i].view = 5;
        gPadButtonMaps[i].radio = 7;
        gPadButtonMaps[i].unk9 = 4;
    }
    gStickSatMargin[1] = 4;
    gPadViewFlag[1] = 0x00400000;
    gPadViewFlag[0] = 0x00400000;
    gStickSatMargin[0] = gStickSatMargin[1];
    gRaceInputActive = 0;
}

/* Adjacent return-only entry; boundary ownership still needs review. */
void func_800110A8(void) {}
