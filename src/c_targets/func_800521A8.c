/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 *SeqReadVarLen(u8 *, s32 *, SeqTrack *, SeqTrackData *);

/* Point a track at its command data and labels and read the delta time of its
 * first command. */
void SeqAttachTrackData(SeqTrack *track, SeqTrackData *data)
{
    track->maxData = data->header->dataSize;
    track->maxLabels = data->header->numLabels;
    track->data = data->data;
    track->cmd = SeqReadVarLen(track->data, &track->delta, track, data);
    track->labels = data->labels;
}
