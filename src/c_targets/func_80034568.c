/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 D_80082750;
extern s32 D_800963C0;
extern s32 D_800D5410;
extern s32 gBitCount2[];
extern s32 gFrameTicks;
extern s32 gLinkSlot;
extern u32 D_8012C204;
extern u8 D_80094960;
extern void TaskSetNext(u32 callback, s32 delay);

/* Every 20 ticks rotate the one-hot selection in context word 5 (bits 8..1)
   to the next bit allowed by D_8012C204; set D_80094960 bits 0xC0 when the
   selection equals 1 << gLinkSlot. */
void PlayerSlotCycleStep(void)
{
    s32 remaining;
    u32 start;

    if (D_80082750 != 0 || (D_800963C0 < 3 && gBitCount2[D_800D5410] >= 3)) {
        D_80094960 &= 0x3F;
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    remaining = gCurrentTask[6] - gFrameTicks;
    gCurrentTask[6] = remaining;
    if (remaining <= 0) {
        gCurrentTask[6] = 20;
        if (gCurrentTask[5] == 1 << gLinkSlot) {
            D_80094960 &= 0x3F;
        }
        start = gCurrentTask[5];
        do {
            gCurrentTask[5] = ((s32)gCurrentTask[5] >> 1) & 0xF;
            if (gCurrentTask[5] == 0) {
                gCurrentTask[5] = 8;
            }
            if (gCurrentTask[5] == start) {
                D_80094960 &= 0x3F;
                TaskSetNext(gCurrentTask[1], -1);
                return;
            }
        } while (!(gCurrentTask[5] & D_8012C204));
        if (gCurrentTask[5] == 1 << gLinkSlot) {
            D_80094960 |= 0xC0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
