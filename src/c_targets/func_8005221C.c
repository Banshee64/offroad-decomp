/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern void SeqInitTrack(SeqTrack *, SeqTrackData *, SeqTrackParams *);
extern void SeqAttachTrackData(SeqTrack *, SeqTrackData *);
extern void SeqPlayTagged(s32, s32);

/* Start a sequence on the first free instance and return its handle, or 0.
 * With `hold` the tracks are set up stopped, for use through the handle.
 * Matching notes (IDO 5.3): the free-track test is written on
 * `gSeqPlayer->tracks + j` before `track` is assigned (retail computes the
 * address into v0 and copies it to s0); `if (count)` keeps count in one
 * register; declaration order sets the stack homes. */
s32 SeqStart(SeqEntry *entry, s32 seqId, s32 tag, s32 hold, SeqTrackParams *params)
{
    SeqTrack *track;
    u8 n;
    s16 left;
    SeqTrackData *data;
    u8 *ids;
    SeqInstance *inst;
    u8 j;
    u8 count;
    u8 i;

    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    SeqLock();
    n = (u8)gSeqMaxInstances;
    for (i = 0; i < n; i++) {
        if (!gSeqPlayer->instances[i].active) {
            break;
        }
    }
    if (i == n) {
        SeqUnlock();
        return 0;
    }
    inst = &gSeqPlayer->instances[i];
    n = (u8)gSeqMaxTracks;
    left = entry->numTracks;
    count = 0;
    ids = inst->tracks;
    for (j = 0; j < n; j++) {
        if ((gSeqPlayer->tracks + j)->active) {
            continue;
        }
        track = gSeqPlayer->tracks + j;
        data = &entry->tracks[count];
        track->instance = i;
        SeqInitTrack(track, data, params);
        SeqAttachTrackData(track, data);
        if (hold) {
            track->held = 1;
            track->stopped = 1;
        } else {
            track->held = 0;
            track->stopped = 0;
            inst->numPlaying++;
        }
        inst->numTracks++;
        gSeqPlayer->numActiveTracks++;
        *ids++ = j;
        count++;
        left--;
        if (left == 0) {
            break;
        }
    }
    if (count) {
        inst->seqId = seqId;
        inst->tag = tag;
        if (hold) {
            inst->held = 1;
            inst->state = SEQ_STATE_STOPPED;
        } else {
            inst->held = 0;
            inst->state = SEQ_STATE_PLAYING;
        }
        inst->volume = 0x80;
        inst->pan = 0x40;
        inst->active = 1;
        gSeqPlayer->numActive++;
    }
    SeqUnlock();
    if (count) {
        return i + 1;
    }
    return 0;
}

void SeqPlay(s32 seqId)
{
    SeqPlayTagged(seqId, 0);
}

void SeqPlayWithParams(s32 seqId, SeqTrackParams *params)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, 0, 0, params);
}

/* 0: not loaded, 1: not playing, 2: stopped, 3: playing. */
s32 SeqGetState(s32 seqId)
{
    u8 count;
    SeqInstance *inst;
    s32 state;
    u8 i;

    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    state = 1;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    i = (u8)gSeqMaxInstances;
    if (count != 0) {
        while (i--) {
            if (inst->active) {
                if (seqId == inst->seqId) {
                    if (inst->state == SEQ_STATE_STOPPED) {
                        state = 2;
                    } else if (inst->state == SEQ_STATE_PLAYING) {
                        state = 3;
                    }
                }
                if (--count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return state;
}
