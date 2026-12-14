/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

extern void SeqExit(s32);
extern void alClose(void *);

/* Shut the audio driver down: exit the sequencer (stopping its timer) and
 * close the synthesizer. */
void AudioClose(void)
{
    SeqExit(1);
    alClose(gAudioManager.globals);
}
