#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alSynSetPriority: only the logical voice's priority changes. */
void alSynSetPriority(ALSynth *drvr, ALVoice *voice, s16 priority) {
    voice->priority = priority;
}
