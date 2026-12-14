/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqRequestStopTag(s32, s32, s32);
extern void SeqDoStopTag(s32, s32, s32);

/* Stop the instances started with tag (queued; SeqRunStopTag runs it from the
 * command queue). */
void SeqStopTag(s32 tag)
{
    SeqRequestStopTag(tag, 0, 0);
}

/* Stop with a given voice release time. */
void SeqStopTagWithRelease(s32 tag, s32 release)
{
    SeqRequestStopTag(tag, 1, release);
}

void SeqRunStopTag(void)
{
    s32 tag;

    SeqReadArgs(&tag, 4);
    SeqDoStopTag(tag, 0, 0);
}

void SeqRunStopTagWithRelease(void)
{
    s32 tag;
    s32 release;

    SeqReadArgs(&release, 4);
    SeqReadArgs(&tag, 4);
    SeqDoStopTag(tag, 1, release);
}
