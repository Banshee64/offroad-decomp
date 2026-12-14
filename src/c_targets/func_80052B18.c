/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqRequestStopAll(s32, s32);
extern void SeqDoStopAll(s32, s32);

/* Stop every sequence (queued; SeqRunStopAll runs it from the command queue). */
void SeqStopAll(void)
{
    SeqRequestStopAll(0, 0);
}

/* Stop everything with a given voice release time. */
void SeqStopAllWithRelease(s32 release)
{
    SeqRequestStopAll(1, release);
}

void SeqRunStopAll(void)
{
    SeqDoStopAll(0, 0);
}

void SeqRunStopAllWithRelease(void)
{
    s32 release;

    SeqReadArgs(&release, 4);
    SeqDoStopAll(1, release);
}
