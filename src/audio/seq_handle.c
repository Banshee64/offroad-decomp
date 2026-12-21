/* Sequence handles and track control (0x80054D30-0x80056520).
 * One retail object: a pad word follows it. */
/* module: 0x80054D30 0x80056520 */
/* ido: 5.3 */
#include "offroad_sequencer.h"

extern SeqInstance *SeqGetInstance(s32);
extern void SeqTrackResume(SeqTrack *, SeqInstance *);
extern SeqTrack *SeqGetTrack(s32, s32);
extern u32 SeqTrackAdvance(SeqTrack *, u32, u8 **);
extern u32 SeqHandleGetTime(s32);
extern u8 gSeqPatchCmd[];
extern void SeqTrackSetProgram(SeqTrack *, s32);
extern void SeqTrackSetPitchBend(SeqTrack *, s32);
extern void SeqTrackSetVolume(SeqTrack *, s32);
extern void SeqTrackSetPan(SeqTrack *, s32);
extern void SeqSendControl(SeqTrack *, s32, void (*)(SeqTrack *, s32));

/* The instance behind a held handle, or 0. */
SeqInstance *SeqGetInstance(s32 handle)
{
    SeqInstance *inst;

    if (handle > 0 && (u32)handle <= gSeqMaxInstances) {
        inst = &gSeqPlayer->instances[(handle - 1) & 0xFF];
        if (inst->held) {
            return inst;
        }
    }
    return 0;
}

/* Track `index` of a held handle, or 0. */
SeqTrack *SeqGetTrack(s32 handle, s32 index)
{
    SeqInstance *inst;
    u8 id;
    SeqTrack *track;

    if (handle > 0 && (u32)handle <= gSeqMaxInstances) {
        inst = &gSeqPlayer->instances[(handle - 1) & 0xFF];
        if (inst->held) {
            id = inst->tracks[index];
            if (id != SEQ_NO_TRACK) {
                track = id + gSeqPlayer->tracks;
                if (track->held) {
                    return track;
                }
            }
        }
    }
    return 0;
}

s32 SeqOpenHandle(s32 seqId)
{
    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    return SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, 0, 1, 0);
}

/* 0: no such handle, 1: stopped, 2: playing. */
s32 SeqGetHandleState(s32 handle)
{
    SeqInstance *inst;
    s32 result;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    result = 0;
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        if (inst->state == SEQ_STATE_STOPPED) {
            result = 1;
        } else if (inst->state == SEQ_STATE_PLAYING) {
            result = 2;
        }
    }
    return result;
}

void SeqCloseHandle(s32 handle)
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
                    track->held = 0;
                    gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
            inst->held = 0;
        }
        SeqUnlock();
    }
}

/* Resume every track of a held handle and apply params to it; the instance
 * becomes playing. */
void SeqHandlePlayWithParams(s32 handle, SeqTrackParams *params)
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

/* Resume one track of a held handle and apply params to it. */
void SeqHandlePlayTrackWithParams(s32 handle, s32 index, SeqTrackParams *params)
{
    SeqInstance *inst;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            track = SeqGetTrack(handle, index);
            if (track != 0) {
                SeqTrackResume(track, inst);
                SeqTrackSetParams(track, params);
            }
        }
        SeqUnlock();
    }
}

void SeqHandlePlayTrack(s32 handle, s32 index)
{
    SeqHandlePlayTrackWithParams(handle, index, 0);
}

void SeqHandleGetParams(s32 handle, SeqTrackParams *params)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            slots = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (slots--) {
                if (*id != SEQ_NO_TRACK) {
                    SeqTrackGetParams(&gSeqPlayer->tracks[*id], params);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleSetParams(s32 handle, SeqTrackParams *params)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;

    if (SeqIsOpen() != 0) {
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            slots = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (slots--) {
                if (*id != SEQ_NO_TRACK) {
                    SeqTrackSetParams(&gSeqPlayer->tracks[*id], params);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleStop(s32 handle)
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
                    gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

void SeqHandleSetTempo(s32 handle, s16 value)
{
    s32 rate;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() != 0) {
        rate = 0;
        SeqLock();
        inst = SeqGetInstance(handle);
        if (inst != 0) {
            left = inst->numTracks;
            slots = gSeqPlayer->tracksPerInstance;
            id = inst->tracks;
            while (slots--) {
                if (*id != SEQ_NO_TRACK) {
                    track = &gSeqPlayer->tracks[*id];
                    track->tempo = value;
                    if (rate == 0) {
                        rate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
                    }
                    track->tickRate = rate;
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        SeqUnlock();
    }
}

/* No callers; its body only calls SeqIsOpen (a stub between the handle
 * functions, arguments unused). */
void SeqHandleUnused1(s32 arg0, s32 arg1, s32 arg2)
{
    SeqIsOpen();
}

s32 SeqHandleRewind(s32 handle)
{
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
            if (*id != SEQ_NO_TRACK) {
                track = &gSeqPlayer->tracks[*id];
                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                track->tickFrac = 0;
                track->time = 0;
                track->cmd = SeqReadVarLen(track->data, &track->delta);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return 0;
}

/* Run a track's command stream forward from its current time to `end`:
 * driver commands (7-0x12) go to the track's driver, control commands
 * (0x13-0x23) to gSeqControlOps, 0x11/0x12 are skipped and 0x22 (end of track)
 * stops early. Each step reads the next delta with SeqReadVarLen.
 * Returns the track's new time; *out gets the last command reached. */
u32 SeqTrackAdvance(SeqTrack *track, u32 end, u8 **out)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    time = track->time + (track->tickFrac >> 16);
    delta = track->delta;
    cmd = track->cmd;
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *track->cmd;
        if (op == SEQ_OP_TRACK_END) {
            done = 0;
            break;
        }
        if (op != SEQ_OP_NOTE_ON && op != SEQ_OP_NOTE_OFF) {
            if (op >= SEQ_OP_PROGRAM && op < SEQ_OP_CALLBACK) {
                gSeqDrivers[track->driver][op](track);
                track->cmd += gSeqOpLengths[op];
                cmd = track->cmd;
                track->cmd = SeqReadVarLen(track->cmd, &delta);
            } else if (op >= SEQ_OP_CALLBACK && op < SEQ_OP_END) {
                gSeqControlOps[op - SEQ_OP_CALLBACK](track);
                if (!track->jumped) {
                    track->cmd += gSeqOpLengths[op];
                    cmd = track->cmd;
                    track->cmd = SeqReadVarLen(track->cmd, &delta);
                } else {
                    cmd = track->cmd;
                    track->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](track);
                cmd = track->cmd;
            }
        } else {
            track->cmd += gSeqOpLengths[op];
            cmd = track->cmd;
            track->cmd = SeqReadVarLen(track->cmd, &delta);
        }
    }
    if (done) {
        track->delta = time - end;
        track->tickFrac = 0;
        track->time = end;
    } else {
        track->delta = 0;
        track->tickFrac = 0;
        track->time = time;
    }
    *out = cmd;
    return track->time;
}

/* Rewind a track to its first command and run it forward to `end`
 * (same command walk as SeqTrackAdvance). */
u32 SeqTrackSeek(SeqTrack *track, u32 end, u8 **out)
{
    s32 pad[2]; /* stack padding: retail frame size */
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    delta = 0;
    time = 0;
    track->cmd = track->data;
    cmd = track->data;
    track->cmd = SeqReadVarLen(cmd, &delta);
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *track->cmd;
        if (op == SEQ_OP_TRACK_END) {
            done = 0;
            break;
        }
        if (op != SEQ_OP_NOTE_ON && op != SEQ_OP_NOTE_OFF) {
            if (op >= SEQ_OP_PROGRAM && op < SEQ_OP_CALLBACK) {
                gSeqDrivers[track->driver][op](track);
                track->cmd += gSeqOpLengths[op];
                cmd = track->cmd;
                track->cmd = SeqReadVarLen(track->cmd, &delta);
            } else if (op >= SEQ_OP_CALLBACK && op < SEQ_OP_END) {
                gSeqControlOps[op - SEQ_OP_CALLBACK](track);
                if (!track->jumped) {
                    track->cmd += gSeqOpLengths[op];
                    cmd = track->cmd;
                    track->cmd = SeqReadVarLen(track->cmd, &delta);
                } else {
                    track->jumped = 0;
                }
            } else {
                gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](track);
            }
        } else {
            track->cmd += gSeqOpLengths[op];
            cmd = track->cmd;
            track->cmd = SeqReadVarLen(track->cmd, &delta);
        }
    }
    if (done) {
        track->delta = time - end;
        track->tickFrac = 0;
        track->time = end;
    } else {
        track->delta = 0;
        track->tickFrac = 0;
        track->time = time;
    }
    *out = cmd;
    return track->time;
}

/* Advance every track of a playing handle by `offset` ticks; returns the
 * handle's longest track time. */
s32 SeqHandleAdvance(s32 handle, u32 offset)
{
    s32 pad[2]; /* stack padding: retail frame size */
    u8 *cmd;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
            if (*id != SEQ_NO_TRACK) {
                track = &gSeqPlayer->tracks[*id];
                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                SeqTrackAdvance(track, track->time + offset, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return SeqHandleGetTime(handle);
}

/* Seek every track of a playing handle to `time` from the start. */
s32 SeqHandleSeek(s32 handle, u32 time)
{
    SeqInstance *inst;
    s32 left;
    u8 *cmd;
    u8 *id;
    s32 slots;
    SeqTrack *track;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
            if (*id != SEQ_NO_TRACK) {
                track = &gSeqPlayer->tracks[*id];
                gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
                SeqTrackSeek(track, time, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    SeqUnlock();
    return SeqHandleGetTime(handle);
}

/* Longest elapsed time among the tracks of a playing handle. */
u32 SeqHandleGetTime(s32 handle)
{
    u32 longest = 0;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    u8 index;
    u32 time;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    SeqLock();
    inst = SeqGetInstance(handle);
    if (inst != 0) {
        left = inst->numTracks;
        slots = gSeqPlayer->tracksPerInstance;
        id = inst->tracks;
        while (slots--) {
            index = *id++;
            if (index != SEQ_NO_TRACK) {
                SeqTrack *track = index + gSeqPlayer->tracks;

                left--;
                if (longest < track->time) {
                    longest = track->time;
                }
                if (left == 0) {
                    break;
                }
            }
        }
    }
    SeqUnlock();
    return longest;
}

void SeqTrackSetProgram(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PROGRAM;
    track->cmd[1] = value & 0xFF;
    track->cmd[2] = value >> 8;
    gSeqDrivers[track->driver][SEQ_OP_PROGRAM](track);
}

void SeqTrackSetPitchBend(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PITCH_BEND;
    track->cmd[1] = value & 0xFF;
    track->cmd[2] = value >> 8;
    gSeqDrivers[track->driver][SEQ_OP_PITCH_BEND](track);
}

void SeqTrackSetVolume(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_VOLUME;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
}

void SeqTrackSetPan(SeqTrack *track, s32 value)
{
    track->cmd[0] = SEQ_OP_PAN;
    track->cmd[1] = value;
    gSeqDrivers[track->driver][SEQ_OP_PAN](track);
}

/* Run a control function on a track with a scratch command buffer. */
void SeqSendControl(SeqTrack *track, s32 value, void (*control)(SeqTrack *, s32))
{
    u8 *saved;

    saved = track->cmd;
    track->cmd = gSeqPatchCmd;
    control(track, value);
    track->cmd = saved;
}

/* Apply the params fields that params->flags selects to a track, sending
 * volume, pan, program and pitch bend through SeqSendControl; clears the
 * duration and loop state first. */
void SeqTrackSetParams(SeqTrack *track, SeqTrackParams *params)
{
    s32 flags;

    track->timed = 0;
    track->looped = 0;
    if (params == 0 || params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        track->volume = params->volume;
        SeqSendControl(track, params->volume, SeqTrackSetVolume);
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        track->pan = params->pan;
        SeqSendControl(track, params->pan, SeqTrackSetPan);
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        track->program = params->program;
        SeqSendControl(track, params->program, SeqTrackSetProgram);
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        track->pitchBend = params->pitchBend;
        SeqSendControl(track, params->pitchBend, SeqTrackSetPitchBend);
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (track->muteGroups & (1 << params->muteGroup)) {
            track->muted = 1;
            gSeqDrivers[track->driver][SEQ_OP_SILENCE](track);
        } else {
            track->muted = 0;
        }
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        track->tempo = params->tempo;
        track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        track->endTime = track->time + params->duration;
        track->timed = 1;
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        track->looped = 1;
    }
}

/* Read a track's current settings back into a parameter block. */
void SeqTrackGetParams(SeqTrack *track, SeqTrackParams *params)
{
    s32 flags;

    if (params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & SEQ_PARAM_VOLUME) {
        params->volume = track->volume;
        if ((flags &= ~SEQ_PARAM_VOLUME) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PAN) {
        params->pan = track->pan;
        if ((flags &= ~SEQ_PARAM_PAN) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        params->program = track->program;
        if ((flags &= ~SEQ_PARAM_PROGRAM) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        params->pitchBend = track->pitchBend;
        if ((flags &= ~SEQ_PARAM_PITCH_BEND) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        params->muteGroup = track->muteGroups;
        if ((flags &= ~SEQ_PARAM_MUTE_GROUP) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_TEMPO) {
        params->tempo = track->tempo;
        if ((flags &= ~SEQ_PARAM_TEMPO) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_DURATION) {
        if (!track->timed) {
            params->flags &= ~SEQ_PARAM_DURATION;
        } else {
            params->duration = track->endTime - track->time;
        }
        if ((flags &= ~SEQ_PARAM_DURATION) == 0) {
            return;
        }
    }
    if (flags & SEQ_PARAM_LOOP) {
        if (!track->looped) {
            params->flags &= ~SEQ_PARAM_LOOP;
        }
    }
}
