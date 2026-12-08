/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *SeqReadVarLen(u8 *, s32 *, SeqTrack *, SeqTrackData *);

void SeqAttachTrackData(SeqTrack *t, SeqTrackData *data)
{
    t->maxData = data->header->dataSize;
    t->maxLabels = data->header->numLabels;
    t->data = data->data;
    t->cmd = SeqReadVarLen(t->data, &t->delta, t, data);
    t->labels = data->labels;
}
