/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqTrackResume(SeqTrack *, SeqInstance *);
extern SeqInstance *SeqGetInstance(s32);
extern void SeqTrackSetParams(SeqTrack *, s32);

/* Resume every track of a held handle and apply params to it; the instance
 * becomes playing. */
void SeqHandlePlayWithParams(s32 handle, s32 params)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            slots = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (slots--) {
                if (*id != SEQ_NO_TRACK) {
                    track = &gSeqPlayer->tracks[*id];
                    SeqTrackResume(track, inst);
                    SeqTrackSetParams(track, params);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
            inst->state = SEQ_STATE_PLAYING;
        }
        SeqUnlock();
    }
}

void SeqHandlePlay(s32 handle)
{
    SeqHandlePlayWithParams(handle, 0);
}
