#include "offroad_libaudio.h"

/* alSynSetPriority: only the logical voice's priority changes. */
void func_8005D0E0(ALSynth *drvr, ALVoice *voice, s16 priority) {
    voice->priority = priority;
}
