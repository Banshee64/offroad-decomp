/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqTickCount;
extern u32 gSeqClockFrac;
extern void SeqRunCommands(void);
extern void SeqUpdateTracks(void);

#define sTickCount gSeqTickCount
#define sClockFrac gSeqClockFrac

/* Called 120 times a second: advance the millisecond clock by 8 1/3 (16.16
 * fixed point), then run the queued commands and the tracks. gSeqClock is
 * volatile: its address is handed to the player. */
s32 SeqTick(void)
{
    sTickCount++;
    sClockFrac += 0x85555;
    gSeqClock += sClockFrac >> 16;
    sClockFrac &= 0xFFFF;
    if (gSeqUpdatesEnabled != 0) {
        SeqRunCommands();
        SeqUpdateTracks();
    }
    return 0;
}
