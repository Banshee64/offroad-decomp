/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Restart the voices saved for a track of sequence `seqId`. */
void SynthRestoreVoices(s16 seqId, u8 trackId, SeqTrack *track)
{
    s32 i;

    for (i = 0; i < gSynthSaveList.count; i++) {
        if (trackId == gSynthSaveList.voices[i].track && seqId == gSynthSaveList.voices[i].seqId &&
            gSynthSaveList.voices[i].region != 0) {
            SynthPlayRegion(track, gSynthSaveList.voices[i].region, gSynthSaveList.voices[i].sound,
                            gSynthSaveList.voices[i].key, gSynthSaveList.voices[i].velocity);
            gSynthSaveList.voices[i].region = 0;
        }
    }
}
