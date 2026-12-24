/* libaudio: alSynSetPriority. One retail object (synsetpriority.o in the SDK archive). */
/* module: 0x8005D0E0 0x8005D0F0 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alSynSetPriority: only the logical voice's priority changes. */
void alSynSetPriority(ALSynth *drvr, ALVoice *voice, s16 priority) {
    voice->priority = priority;
}
