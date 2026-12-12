/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void (*gAudioErrorCallback)();

/* Callers pass a message and two values. The callback is called without
 * loading arguments, so it sees them too. */
void AudioReportError(void)
{
    if (gAudioErrorCallback != 0) {
        gAudioErrorCallback();
    }
}
