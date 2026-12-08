/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoSetEffectVolume(u8);

/* Set the master volume of every sound effect. */
void SeqSetEffectVolume(s8 volume)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_EFFECT_VOLUME);
    SeqQueueArgs(&volume, 1);
    SeqUnlock();
}

void SeqRunSetEffectVolume(void)
{
    u8 volume;

    SeqReadArgs(&volume, 1);
    SeqDoSetEffectVolume(volume);
}
