/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Point a track at its command data and labels and read the delta time of its
 * first command. */
void SeqAttachTrackData(SeqTrack *track, SeqTrackData *data)
{
    track->maxData = data->header->dataSize;
    track->maxLabels = data->header->numLabels;
    track->data = data->data;
    track->cmd = SeqReadVarLen(track->data, &track->delta);
    track->labels = data->labels;
}
