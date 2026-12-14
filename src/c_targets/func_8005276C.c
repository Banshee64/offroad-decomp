/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqRequestStop(s32, s32, s32);
extern void SeqDoStop(s32, s32, s32);

/* Stop a sequence (queued; SeqRunStop runs it from the command queue). */
void SeqStop(s32 seqId)
{
    SeqRequestStop(seqId, 0, 0);
}

/* Stop with a given voice release time. */
void SeqStopWithRelease(s32 seqId, s32 release)
{
    SeqRequestStop(seqId, 1, release);
}

void SeqRunStop(void)
{
    s32 seqId;

    SeqReadArgs(&seqId, 4);
    SeqDoStop(seqId, 0, 0);
}

void SeqRunStopWithRelease(void)
{
    s32 seqId;
    s32 release;

    SeqReadArgs(&release, 4);
    SeqReadArgs(&seqId, 4);
    SeqDoStop(seqId, 1, release);
}
