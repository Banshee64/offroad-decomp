/* ido: 5.3 */
#include "offroad_sequencer.h"

extern void (*gAudioErrorCallback)();

/* Register the function AudioReportError calls. */
void AudioSetErrorCallback(void (*callback)())
{
    gAudioErrorCallback = callback;
}
