/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void (*D_8008B6C0)();

/* Callers pass a message and two values. The callback is called without
 * loading arguments, so it sees them too. */
void AudioReportError(void)
{
    if (D_8008B6C0 != 0) {
        D_8008B6C0();
    }
}
