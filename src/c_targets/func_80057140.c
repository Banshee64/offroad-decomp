/* ido: 5.3 */
#include "offroad_sequencer.h"

extern void (*D_8008B6C0)();

/* Register the function AudioReportError calls. */
void AudioSetErrorCallback(void (*callback)())
{
    D_8008B6C0 = callback;
}
