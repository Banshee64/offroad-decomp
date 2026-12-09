/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

/* Stop every copy of a sound's sequence. No callers found. */
void SoundStopSequence(u32 id)
{
    SeqStop((u16)gSoundDefs[id / 3].seqId);
}
