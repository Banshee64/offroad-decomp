/* kmc-flags: -g */
/* kmc-rodata: 0x80087AF8 44 */
#include "offroad_types.h"

extern s32 gPakReady[];
extern s32 gRumblePresent[];
extern u8 gPakFs[][104];
extern u8 gRumbleFs[][104];
extern u8 gCabinetLamps[];
extern s32 PakInit(void *, s32);
extern s32 RumbleInit(void *, s32);

/* Run the pak routine on the separate pak stack that grows down from
   gCabinetLamps; retail keeps the stack top in a frame slot and switches
   through $8 around each call. */
#define PAK_STACK_ENTER(top) \
    __asm__ volatile("lw $8, %0\n\tsw $29, 0($8)\n\taddiu $8, $8, -8\n\taddu $29, $8, $0" : : "m"(top) : "$8", "memory")
#define PAK_STACK_LEAVE() __asm__ volatile("addiu $29, $29, 8\n\tlw $29, 0($29)" : : : "memory")

/* Initialise the Controller Pak on `port`. On status 10 (PFS_ERR_ID_FATAL, as
   a Rumble Pak answers) try osMotorInit: a Rumble Pak sets gRumblePresent and
   returns 1. Status 2 retries. Returns 0 when the pak is ready, 6 for statuses
   3/4, 2 for status 10 without a Rumble Pak, else 1. */
s32 PakInitPort(s32 port)
{
    u8 *top;
    s32 result;

    top = gCabinetLamps;
    PAK_STACK_ENTER(top);
    gRumblePresent[port] = 0;
    gPakReady[port] = 0;
    result = PakInit(gPakFs[port], port);
    PAK_STACK_LEAVE();
    if (result == 10) {
        s32 motorResult;

        PAK_STACK_ENTER(top);
        motorResult = RumbleInit(gRumbleFs[port], port);
        PAK_STACK_LEAVE();
        if (motorResult == 0) {
            gRumblePresent[port] = 1;
            return 1;
        }
    }
    switch (result) {
    case 0:
        gPakReady[port] = 1;
        return 0;
    case 2:
        return PakInitPort(port);
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}
