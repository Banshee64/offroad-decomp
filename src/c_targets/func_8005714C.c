/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void (*gAudioErrorCallback)(char *message, s32 arg1, s32 arg2);

/* Pass a message and two values on to the error callback, if one is set. */
void AudioReportError(char *message, s32 arg1, s32 arg2)
{
    if (gAudioErrorCallback != 0) {
        gAudioErrorCallback(message, arg1, arg2);
    }
}
