/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

extern void SeqExit(s32);
extern void alClose(void *);

void AudioClose(void)
{
    SeqExit(1);
    alClose(gAudioManager.globals);
}
