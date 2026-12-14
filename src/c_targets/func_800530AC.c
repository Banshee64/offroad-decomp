/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Set the effect master volume and send each effect track a volume command
 * (its own volume, from a scratch buffer) so the driver applies it. */
void SeqDoSetEffectVolume(u8 volume)
{
    u8 n;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    u8 buf[4];
    SeqTrack *track;
    u8 *savedCmd;

    if (SeqIsOpen() != 0) {
        gSeqEffectVolume = volume;
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    left = inst->numTracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    id = inst->tracks;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (track->soundClass == SEQ_CLASS_EFFECT) {
                                savedCmd = track->cmd;
                                track->cmd = buf;
                                buf[0] = SEQ_OP_VOLUME;
                                track->cmd[1] = track->volume;
                                track->volume = 0;
                                gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
                                track->cmd = savedCmd;
                            }
                            if (--left == 0) {
                                break;
                            }
                        }
                        id++;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqUnlock();
    }
}
