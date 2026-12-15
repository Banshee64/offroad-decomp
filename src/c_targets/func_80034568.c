/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern s32 gLinkPlayerCount;
extern s32 gBitCount2[];
extern s32 gLinkSlot;

/* Every 20 ticks rotate the one-hot selection in context word 5 (bits 8..1)
   to the next bit allowed by gLinkSlotMask; set gCabinetLamps bits 0xC0 when the
   selection equals 1 << gLinkSlot. */
void PlayerSlotCycleStep(void)
{
    s32 remaining;
    u32 start;

    if (gLinkDisabled != 0 || (gLinkPlayerCount < 3 && gBitCount2[gLinkPresentMask] >= 3)) {
        gCabinetLamps &= 0x3F;
        TaskSetNext(TASK_CTX(u32)[1], -1);
        return;
    }
    remaining = TASK_CTX(u32)[6] - gFrameTicks;
    TASK_CTX(u32)[6] = remaining;
    if (remaining <= 0) {
        TASK_CTX(u32)[6] = 20;
        if (TASK_CTX(u32)[5] == 1 << gLinkSlot) {
            gCabinetLamps &= 0x3F;
        }
        start = TASK_CTX(u32)[5];
        do {
            TASK_CTX(u32)[5] = ((s32)TASK_CTX(u32)[5] >> 1) & 0xF;
            if (TASK_CTX(u32)[5] == 0) {
                TASK_CTX(u32)[5] = 8;
            }
            if (TASK_CTX(u32)[5] == start) {
                gCabinetLamps &= 0x3F;
                TaskSetNext(TASK_CTX(u32)[1], -1);
                return;
            }
        } while (!(TASK_CTX(u32)[5] & gLinkSlotMask));
        if (TASK_CTX(u32)[5] == 1 << gLinkSlot) {
            gCabinetLamps |= 0xC0;
        }
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
