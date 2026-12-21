/* Sequence pause and resume (0x80053500-0x80054010).
 * One retail object: a pad word follows it. */
/* module: 0x80053500 0x80054010 */
/* ido: 5.3 */
#include "offroad_sequencer.h"

extern void SeqDoPause(s32, s32);
extern void SeqTrackPause(SeqTrack *, SeqInstance *);
extern void SeqDoResume(s32);
extern void SeqTrackResume(SeqTrack *, SeqInstance *);
extern void SeqDoPauseAll(s32, s32);
extern void SeqDoResumeAll(s32);

/* Let a stopped track run and count it in its instance. */
void SeqTrackResume(SeqTrack *track, SeqInstance *inst)
{
    if (track->stopped) {
        track->muted = 0;
        track->stopped = 0;
        if (++inst->numPlaying != 0) {
            inst->state = SEQ_STATE_PLAYING;
        }
    }
}

/* Stop and mute a running track; the instance stops with its last track. */
void SeqTrackPause(SeqTrack *track, SeqInstance *inst)
{
    if (!track->stopped) {
        track->muted = 1;
        track->stopped = 1;
        if (--inst->numPlaying == 0) {
            inst->state = SEQ_STATE_STOPPED;
        }
    }
}

/* Mark the instances of seqId pause-pending and queue a pause command; mode 1
 * also silences their voices (SeqDoPause). */
void SeqRequestPause(s32 seqId, s32 mode)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    count--;
                    if (seqId == inst->seqId) {
                        inst->pausePending = 1;
                    }
                    if (count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_PAUSE);
        SeqQueueArgs(&seqId, 4);
        SeqQueueArgs(&mode, 4);
        SeqUnlock();
    }
}

void SeqRunPause(void)
{
    s32 seqId;
    s32 mode;

    SeqReadArgs(&seqId, 4);
    SeqReadArgs(&mode, 4);
    SeqDoPause(seqId, mode);
}

/* Pause every track of the pause-pending instances of seqId; mode 1 also
 * silences their voices through the driver. */
void SeqDoPause(s32 seqId, s32 mode)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->pausePending) {
                        inst->pausePending = 0;
                        left = inst->numTracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        id = inst->tracks;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                SeqTrackPause(track, inst);
                                if (mode == 1) {
                                    gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                                }
                                if (--left == 0) {
                                    break;
                                }
                            }
                            id++;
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
    }
}

void SeqRequestResume(s32 seqId)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    count--;
                    if (seqId == inst->seqId) {
                        inst->resumePending = 1;
                    }
                    if (count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_RESUME);
        SeqQueueArgs(&seqId, 4);
        SeqUnlock();
    }
}

void SeqRunResume(void)
{
    s32 seqId;

    SeqReadArgs(&seqId, 4);
    SeqDoResume(seqId);
}

/* Resume every track of the resume-pending instances of seqId. */
void SeqDoResume(s32 seqId)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 left;
    u8 *id;
    s32 slots;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->resumePending) {
                        left = inst->numTracks;
                        inst->resumePending = 0;
                        id = inst->tracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                SeqTrackResume(&gSeqPlayer->tracks[*id], inst);
                                if (--left == 0) {
                                    break;
                                }
                            }
                            id++;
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
    }
}

/* Mark every active instance pause-pending and queue a pause-all command. */
void SeqRequestPauseAll(s32 silence, s32 saveFlags)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    inst->pausePending = 1;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_PAUSE_ALL);
        SeqQueueArgs(&silence, 4);
        SeqQueueArgs(&saveFlags, 4);
        SeqUnlock();
    }
}

void SeqRunPauseAll(void)
{
    s32 silence;
    s32 saveFlags;

    SeqReadArgs(&silence, 4);
    SeqReadArgs(&saveFlags, 4);
    SeqDoPauseAll(silence, saveFlags);
}

/* With `silence` set to 1 the playing voices are stopped too, and the kinds in
 * `saveFlags` (SYNTH_SAVE_*) are kept for SeqDoResumeAll. */
void SeqDoPauseAll(s32 silence, s32 saveFlags)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        if (silence == 1) {
            SynthBeginSave(saveFlags);
        }
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active && inst->pausePending) {
                    left = inst->numTracks;
                    inst->pausePending = 0;
                    id = inst->tracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (silence == 1) {
                                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                            }
                            SeqTrackPause(track, inst);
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
        if (silence == 1) {
            SynthEndSave();
        }
        SeqUnlock();
    }
}

/* Mark every active instance resume-pending and queue a resume-all command. */
void SeqRequestResumeAll(s32 restore)
{
    s32 count;
    SeqInstance *inst;
    u32 n;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        n = gSeqMaxInstances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    inst->resumePending = 1;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqQueueCommand(SEQ_CMD_RESUME_ALL);
        SeqQueueArgs(&restore, 4);
        SeqUnlock();
    }
}

void SeqRunResumeAll(void)
{
    s32 restore;

    SeqReadArgs(&restore, 4);
    SeqDoResumeAll(restore);
}

/* `restore` restarts the voices saved by SeqDoPauseAll. */
void SeqDoResumeAll(s32 restore)
{
    u32 n;
    s32 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active && inst->resumePending) {
                    left = inst->numTracks;
                    inst->resumePending = 0;
                    id = inst->tracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            SeqTrackResume(track, inst);
                            if (restore != 0) {
                                SynthRestoreVoices(inst->seqId, *id, track);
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
