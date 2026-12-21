/* Tagged sequences: play, update and stop by tag (0x80054010-0x800549E0).
 * One retail object: a pad word follows it. */
/* module: 0x80054010 0x800549E0 */
/* ido: 5.3 */
#include "offroad_sequencer.h"

extern void SeqRequestStopTag(s32, s32, s32);
extern void SeqDoStopTag(s32, s32, s32);

/* Start a sequence with a tag that SeqUpdateTag, SeqStopTag and
 * SeqGetTagState select it by. */
void SeqPlayTagged(s32 seqId, s32 tag)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, tag, 0, 0);
}

/* Start a tagged sequence with track settings from params. */
void SeqPlayTaggedWithParams(s32 seqId, s32 tag, SeqTrackParams *params)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, tag, 0, params);
}

/* Apply the params fields that params->flags selects to a running track;
 * volume, pan and pitch bend go to the driver as commands from a scratch
 * buffer. */
void SeqApplyParams(SeqTrack *track, SeqTrackParams *params)
{
    u8 *saved;
    s32 flags;
    u8 buf[4];
    s32 pad; /* stack padding: retail frame size */

    if (params != 0 && params->flags != 0) {
        flags = params->flags;
        if (flags & SEQ_PARAM_VOLUME) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_VOLUME;
            track->cmd[1] = params->volume;
            gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_PAN) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_PAN;
            track->cmd[1] = params->pan;
            gSeqDrivers[track->driver][SEQ_OP_PAN](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_PROGRAM) {
            track->program = params->program;
        }
        if (flags & SEQ_PARAM_PITCH_BEND) {
            saved = track->cmd;
            track->cmd = buf;
            buf[0] = SEQ_OP_PITCH_BEND;
            track->cmd[1] = params->pitchBend & 0xFF;
            track->cmd[2] = (params->pitchBend >> 8) & 0xFF;
            gSeqDrivers[track->driver][SEQ_OP_PITCH_BEND](track);
            track->cmd = saved;
        }
        if (flags & SEQ_PARAM_MUTE_GROUP) {
            if (track->muteGroups & (1 << params->muteGroup)) {
                track->muted = 1;
            } else {
                track->muted = 0;
            }
        }
        if (flags & SEQ_PARAM_TEMPO) {
            track->tempo = params->tempo;
            track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
        }
        if (flags & SEQ_PARAM_DURATION) {
            track->endTime = track->time + params->duration;
            track->timed = 1;
        }
        if (flags & SEQ_PARAM_LOOP) {
            track->looped = 1;
        }
    }
}

/* Change the settings of every track started with `tag`. */
void SeqUpdateTag(s32 tag, SeqTrackParams *params)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_UPDATE_TAG);
    SeqQueueArgs(&tag, 4);
    SeqQueueArgs(params, sizeof(SeqTrackParams));
    SeqUnlock();
}

void SeqRunUpdateTag(void)
{
    s32 tag;
    SeqTrackParams params;

    SeqReadArgs(&tag, 4);
    SeqReadArgs(&params, sizeof(SeqTrackParams));
    SeqDoUpdateTag(tag, &params);
}

/* Apply params to every track of the instances started with tag. */
void SeqDoUpdateTag(s32 tag, SeqTrackParams *params)
{
    u8 i;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (tag == inst->tag) {
                        left = inst->numTracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        id = inst->tracks;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                if (params != 0) {
                                    SeqApplyParams(track, params);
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

/* State of the instances started with tag: 1 none, 2 stopped, 3 playing (the
 * last match wins). */
s32 SeqGetTagState(s32 tag)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 result;
    u8 i;
    u8 count;
    SeqInstance *inst;

    if (SeqIsOpen() == 0) {
        return 1;
    }
    result = 1;
    SeqLock();
    i = (u8)gSeqMaxInstances;
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    if (count != 0) {
        while (i--) {
            if (inst->active) {
                if (tag == inst->tag) {
                    if (inst->state == SEQ_STATE_STOPPED) {
                        result = 2;
                    } else if (inst->state == SEQ_STATE_PLAYING) {
                        result = 3;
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
    return result;
}

/* Mark the instances started with tag stop-pending and queue a stop-tag
 * command (with a voice release time when useRelease is set). */
void SeqRequestStopTag(s32 tag, s32 useRelease, s32 release)
{
    u8 count;
    SeqInstance *inst;
    u8 i;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (tag == inst->tag) {
                        inst->stopPending = 1;
                        inst->pausePending = 0;
                        inst->resumePending = 0;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        if (useRelease) {
            SeqQueueCommand(SEQ_CMD_STOP_TAG_RELEASE);
            SeqQueueArgs(&release, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP_TAG);
        }
        SeqQueueArgs(&tag, 4);
        SeqUnlock();
    }
}

/* Stop the instances started with tag (queued; SeqRunStopTag runs it from the
 * command queue). */
void SeqStopTag(s32 tag)
{
    SeqRequestStopTag(tag, 0, 0);
}

/* Stop with a given voice release time. */
void SeqStopTagWithRelease(s32 tag, s32 release)
{
    SeqRequestStopTag(tag, 1, release);
}

void SeqRunStopTag(void)
{
    s32 tag;

    SeqReadArgs(&tag, 4);
    SeqDoStopTag(tag, 0, 0);
}

void SeqRunStopTagWithRelease(void)
{
    s32 tag;
    s32 release;

    SeqReadArgs(&release, 4);
    SeqReadArgs(&tag, 4);
    SeqDoStopTag(tag, 1, release);
}

/* Stop every track of the stop-pending instances started with tag through its
 * driver, with a temporary voice release time when useRelease is set. */
void SeqDoStopTag(s32 tag, s32 useRelease, s32 release)
{
    u8 i;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;
    s32 saved;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        i = (u8)gSeqMaxInstances;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            if (useRelease != 0) {
                saved = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (i--) {
                if (inst->active) {
                    if (tag == inst->tag && inst->stopPending) {
                        left = inst->numTracks;
                        inst->stopPending = 0;
                        id = inst->tracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                gSeqDrivers[track->driver][SEQ_OP_STOP](track);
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
            if (useRelease != 0) {
                SynthSetRelease(saved);
            }
        }
        SeqUnlock();
    }
}
