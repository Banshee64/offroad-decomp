/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gLinkDisabled;
extern s32 gLinkPlayerCount;
extern s32 gLinkPresentMask;
extern s32 gBitCount2[];
extern s32 gFrameTicks;
extern s32 gLinkSlot;
extern u32 gLinkSlotMask;
extern u8 gCabinetLamps;
extern void TaskSetNext(u32 callback, s32 delay);

/* Every 20 ticks rotate the one-hot selection in context word 5 (bits 8..1)
   to the next bit allowed by gLinkSlotMask; set gCabinetLamps bits 0xC0 when the
   selection equals 1 << gLinkSlot. */
void PlayerSlotCycleStep(void)
{
    s32 remaining;
    u32 start;

    if (gLinkDisabled != 0 || (gLinkPlayerCount < 3 && gBitCount2[gLinkPresentMask] >= 3)) {
        gCabinetLamps &= 0x3F;
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    remaining = gCurrentTask[6] - gFrameTicks;
    gCurrentTask[6] = remaining;
    if (remaining <= 0) {
        gCurrentTask[6] = 20;
        if (gCurrentTask[5] == 1 << gLinkSlot) {
            gCabinetLamps &= 0x3F;
        }
        start = gCurrentTask[5];
        do {
            gCurrentTask[5] = ((s32)gCurrentTask[5] >> 1) & 0xF;
            if (gCurrentTask[5] == 0) {
                gCurrentTask[5] = 8;
            }
            if (gCurrentTask[5] == start) {
                gCabinetLamps &= 0x3F;
                TaskSetNext(gCurrentTask[1], -1);
                return;
            }
        } while (!(gCurrentTask[5] & gLinkSlotMask));
        if (gCurrentTask[5] == 1 << gLinkSlot) {
            gCabinetLamps |= 0xC0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
