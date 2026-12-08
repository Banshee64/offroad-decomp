/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqDoSetMusicVolume(u8);

/* Set the master volume of every music track. */
void SeqSetMusicVolume(s8 volume)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_MUSIC_VOLUME);
    SeqQueueArgs(&volume, 1);
    SeqUnlock();
}

void SeqRunSetMusicVolume(void)
{
    u8 volume;

    SeqReadArgs(&volume, 1);
    SeqDoSetMusicVolume(volume);
}
