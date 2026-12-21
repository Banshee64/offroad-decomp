/* MIDI variable-length numbers, the null driver, sequence opcodes and track
 * update (0x80057DB0-0x80059600).
 * One retail object: a pad word follows it. */
/* module: 0x80057DB0 0x80059600 */
/* ido: 5.3 */
/* section: .bss 0x8008DAE0 */
#include "offroad_sequencer.h"

extern u8 gSeqOpNumTracks;
extern SeqTrack *gSeqOpTracks;
extern SeqInstance *gSeqOpInstances;
extern SeqPlayer *gSeqOpPlayer;

/*
 * Sequence player object (0x80057DB0-0x80059600, one IDO 5.3 source file):
 * command stubs, the variable-length quantity helpers, the per-opcode track
 * handlers and the per-frame track update. It must stay one translation
 * unit: IDO -O2 knows SeqReadVarLen does not touch the update loop's
 * function-local statics, so SeqUpdateTracks keeps them in registers across calls.
 */

#define sNumTracks gSeqOpNumTracks
#define sTracks gSeqOpTracks
#define sInstances gSeqOpInstances
#define sPlayer gSeqOpPlayer

#define CMD(t) ((SeqCmd *)(t)->cmd)
#define CMD16(p, i) ((p)[(i) + 1] << 8 | (p)[i])

/* No callers: three request stubs whose bodies only check SeqIsLoaded or
 * SeqIsOpen, then the VLQ helpers and the null driver. */
void SeqOpsUnused1(s32 handle, s32 arg1, s32 arg2)
{
    SeqIsLoaded(handle);
}

void SeqOpsUnused2(s32 arg0, s32 arg1)
{
    SeqIsOpen();
}

void SeqOpsUnused3(s32 handle, s32 arg1, s32 arg2)
{
    if (SeqIsLoaded(handle) != 0) {
        SeqIsLoaded(arg1);
    }
}

/* Read a MIDI-style variable-length quantity. */
u8 *SeqReadVarLen(u8 *src, s32 *out)
{
    static s32 value;
    static u8 byte;

    value = *src++;
    if (value & 0x80) {
        value &= 0x7F;
        do {
            byte = *src;
            value = (byte & 0x7F) + (value << 7);
            src++;
        } while (byte & 0x80);
    }
    *out = value;
    return src;
}

/* Write a variable-length quantity. */
u8 *SeqWriteVarLen(u8 *dst, u32 value)
{
    u8 *digit;
    u8 buf[8];

    buf[0] = value & 0x7F;
    digit = &buf[1];
    value >>= 7;
    while (value != 0) {
        *digit = (value & 0x7F) | 0x80; value >>= 7;
        digit++;
    }
    digit--;
    for (;;) {
        *dst++ = *digit;
        if (!(*digit & 0x80)) {
            break;
        }
        digit--;
    }
    return dst;
}

/* Length of a value written as a variable-length quantity. */
u8 SeqVarLenSize(u32 value)
{
    u8 *dst;
    u8 *digit;
    u8 buf[4];
    u8 out[16];

    dst = out;

    buf[0] = value & 0x7F;
    digit = &buf[1];
    value >>= 7;
    while (value != 0) {
        *digit = (value & 0x7F) | 0x80; value >>= 7;
        digit++;
    }
    digit--;
    for (;;) {
        *dst++ = *digit;
        if (!(*digit & 0x80)) {
            break;
        }
        digit--;
    }
    return dst - out;
}

void SeqNullInit(SeqPlayer *player)
{
    sPlayer = player;
    sTracks = sPlayer->tracks;
    sInstances = sPlayer->instances;
    sNumTracks = gSeqMaxTracks;
}

void SeqNullExit(s32 player)
{
}

void SeqNullUpdate(s32 tracks)
{
}

void SeqNullDriver3(s32 arg0)
{
}

void SeqNullDriver4(s32 arg0)
{
}

void SeqNullStop(SeqTrack *track)
{
    static SeqInstance *inst;
    static u8 *id;
    static s32 i;

    inst = &sPlayer->instances[track->instance];
    if (!track->stopped) {
        track->stopped = 1;
        if (--inst->numPlaying == 0) {
            inst->state = SEQ_STATE_STOPPED;
        }
    }
    if (!track->held) {
        i = sPlayer->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id == track->id) {
                *id++ = SEQ_NO_TRACK;
                break;
            }
            id++;
        }
        track->active = 0;
        sPlayer->numActiveTracks--;
        if (--inst->numTracks == 0) {
            inst->active = 0;
            sPlayer->numActive--;
        }
    }
    track->timed = 0;
}

void SeqNullSilence(SeqTrack *track)
{
}

void SeqNullProgram(SeqTrack *track)
{
    static u8 value;

    track->program = value = CMD16(track->cmd, 1);
}

void SeqNullOp08(SeqTrack *track)
{
}

void SeqNullPitchBend(SeqTrack *track)
{
    static s16 value;

    track->pitchBend = value = CMD16(track->cmd, 1);
}

void SeqNullOp0A(SeqTrack *track)
{
}

void SeqNullOp0B(SeqTrack *track)
{
}

void SeqNullVolume(SeqTrack *track)
{
    static u8 value;

    track->volume = value = track->cmd[1];
}

void SeqNullPan(SeqTrack *track)
{
    static u8 value;

    track->pan = value = track->cmd[1];
}

void SeqNullSustain(SeqTrack *track)
{
}

void SeqNullReverb(SeqTrack *track)
{
}

void SeqNullOp10(SeqTrack *track)
{
}

void SeqNullNoteOn(SeqTrack *track)
{
}

void SeqNullNoteOff(SeqTrack *track)
{
}

void SeqOpCallback(SeqTrack *track)
{
    static u8 i;
    static u8 n;
    static SeqCallback *hook;

    n = sPlayer->numCallbacks;
    if (n != 0) {
        hook = sPlayer->callbacks;
        i = (u8)gSeqMaxCallbacks;
        while (i--) {
            if (hook->active) {
                if (hook->id == CMD(track)->arg1) {
                    hook->value = CMD16(track->cmd, 2);
                    hook->func(hook->id, hook->value);
                    return;
                }
                if (--n == 0) {
                    break;
                }
            }
            hook++;
        }
    }
}

void SeqOpGateJump(SeqTrack *track)
{
    static s16 pattern;
    static u8 *dst;
    static u8 *counter;

    counter = &(track->instance + sInstances)->gates[CMD(track)->arg1];
    if (*counter != 0) {
        if (*counter == 0xFF) {
            *counter = CMD(track)->arg2;
        }
        pattern = CMD16(track->cmd, 3);
        if (pattern >= 0 && pattern < track->numLabels) {
            dst = (u8 *)track->labels[pattern];
            dst += (u32)track->data;
            track->cmd = dst;
            track->delta = 0;
            track->jumped = 1;
        }
    }
}

void SeqOpCounterJump(SeqTrack *track)
{
    static s16 pattern;
    static u8 *dst;
    static u8 *counter;

    counter = &(track->instance + sInstances)->counters[CMD(track)->arg1];
    if (*counter != 0) {
        if (*counter == 0xFF) {
            *counter = CMD(track)->arg2;
        } else {
            (*counter)--;
        }
        pattern = CMD16(track->cmd, 3);
        if (pattern >= 0 && pattern < track->numLabels) {
            dst = (u8 *)track->labels[pattern];
            dst += (u32)track->data;
            track->cmd = dst;
            track->delta = 0;
            track->jumped = 1;
        }
    }
}

void SeqOpResetGates(SeqTrack *track)
{
    static u8 i;
    static u8 *counter;
    u8 which;

    which = track->cmd[1];
    if (which == 0xFF) {
        counter = (track->instance + sInstances)->gates;
        i = (u8)gSeqMaxGates;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->instance + sInstances)->gates[which];
        *counter = 0xFF;
    }
}

void SeqOpResetCounters(SeqTrack *track)
{
    static u8 i;
    static u8 *counter;
    u8 which;

    which = track->cmd[1];
    if (which == 0xFF) {
        counter = (track->instance + sInstances)->counters;
        i = (u8)gSeqMaxCounters;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->instance + sInstances)->counters[which];
        *counter = 0xFF;
    }
}

void SeqOpSetCounter(SeqTrack *track)
{
    static u8 *counter;

    counter = &(track->instance + sInstances)->counters[CMD(track)->arg1];
    *counter = CMD(track)->arg2;
}

void SeqOpSeqTempo(SeqTrack *track)
{
    static s16 i;
    static u8 n;
    static u8 *id;
    static SeqTrack *other;
    static SeqInstance *inst;

    inst = track->instance + sInstances;
    i = sPlayer->bank->sequences[inst->seqId].numTracks;
    n = inst->numTracks;
    id = inst->tracks;
    while (i--) {
        if (*id != SEQ_NO_TRACK) {
            other = &sTracks[*id];
            other->tempo = CMD16(track->cmd, 1);
            other->tickRate = SeqCalcTickRate(SeqGetFrameRate(), other->ticksPerBeat, other->tempo);
            if (--n == 0) {
                break;
            }
        }
        id++;
    }
}

void SeqOpSeqCall(SeqTrack *track)
{
    static s16 pattern;
    static s16 i;
    static u8 *dst;
    static u8 n;
    static u8 *id;
    static SeqTrack *other;
    static SeqInstance *inst;

    pattern = CMD16(track->cmd, 1);
    if (pattern >= 0 && pattern < track->numLabels) {
        inst = track->instance + sInstances;
        i = sPlayer->bank->sequences[inst->seqId].numTracks;
        n = inst->numTracks;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &sTracks[*id];
                *other->stack = other->cmd + gSeqOpLengths[SEQ_OP_SEQ_CALL];
                other->stack++;
                dst = (u8 *)other->labels[pattern];
                dst += (u32)other->data;
                other->cmd = dst;
                other->delta = 0;
                other->jumped = 1;
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    }
}

void SeqOpSeqJump(SeqTrack *track)
{
    static s16 pattern;
    static s16 i;
    static u8 *dst;
    static u8 n;
    static u8 *id;
    static SeqTrack *other;
    static SeqInstance *inst;

    pattern = CMD16(track->cmd, 1);
    if (pattern >= 0 && pattern < track->numLabels) {
        inst = track->instance + sInstances;
        i = sPlayer->bank->sequences[inst->seqId].numTracks;
        n = inst->numTracks;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &sTracks[*id];
                dst = (u8 *)other->labels[pattern];
                dst += (u32)other->data;
                other->cmd = dst;
                other->delta = 0;
                other->jumped = 1;
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    }
}

void SeqOpSeqReturn(SeqTrack *track)
{
    static s16 i;
    static u8 n;
    static u8 *id;
    static SeqTrack *other;
    static SeqInstance *inst;

    inst = track->instance + sInstances;
    i = sPlayer->bank->sequences[inst->seqId].numTracks;
    n = inst->numTracks;
    id = inst->tracks;
    while (i--) {
        if (*id != SEQ_NO_TRACK) {
            other = &sTracks[*id];
            other->stack--;
            other->cmd = *other->stack;
            other->delta = 0;
            other->jumped = 1;
            if (--n == 0) {
                return;
            }
        }
        id++;
    }
}

void SeqOpSeqEnd(SeqTrack *track)
{
    static SeqInstance *inst;
    static SeqTrack *other;
    static u8 *id;
    static s32 n;
    static s32 i;

    if (!track->held) {
        inst = &sPlayer->instances[track->instance];
        n = inst->numTracks;
        i = sPlayer->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &sTracks[*id];
                gSeqDrivers[other->driver][SEQ_OP_STOP](other);
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    } else {
        inst = &sPlayer->instances[track->instance];
        n = inst->numTracks;
        i = sPlayer->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &sTracks[*id];
                gSeqDrivers[other->driver][SEQ_OP_STOP](other);
                if (--n == 0) {
                    break;
                }
            }
            id++;
        }
        track->jumped = 1;
    }
}

void SeqOpTrackTempo(SeqTrack *track)
{
    track->tempo = CMD16(track->cmd, 1);
    track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
}

void SeqOpTrackCall(SeqTrack *track)
{
    s16 pattern = CMD16(track->cmd, 1);
    u8 *cmd;

    if (pattern >= 0 && pattern < track->numLabels) {
        *track->stack = track->cmd + gSeqOpLengths[SEQ_OP_SEQ_CALL];
        track->stack++;
        cmd = (u8 *)track->labels[pattern];
        cmd += (u32)track->data;
        track->cmd = cmd;
        track->delta = 0;
        track->jumped = 1;
    }
}

void SeqOpTrackJump(SeqTrack *track)
{
    s16 pattern = CMD16(track->cmd, 1);
    u8 *cmd;

    if (pattern >= 0 && pattern < track->numLabels) {
        cmd = (u8 *)track->labels[pattern];
        cmd += (u32)track->data;
        track->cmd = cmd;
        track->delta = 0;
        track->jumped = 1;
    }
}

void SeqOpTrackReturn(SeqTrack *track)
{
    track->stack--;
    track->cmd = *track->stack;
    track->cmd = SeqReadVarLen(track->cmd, &track->delta);
    track->delta = 0;
    track->jumped = 1;
}

void SeqOpTrackEnd(SeqTrack *track)
{
    if (!track->held) {
        if (track->looped && track->time >= 0x10) {
            track->jumped = 1;
            track->cmd = track->data;
            track->cmd = SeqReadVarLen(track->cmd, &track->delta);
            return;
        }
        gSeqDrivers[track->driver][SEQ_OP_STOP](track);
    } else {
        if (track->looped && track->time >= 0x10) {
            track->jumped = 1;
            track->cmd = track->data;
            track->cmd = SeqReadVarLen(track->cmd, &track->delta);
            return;
        }
        gSeqDrivers[track->driver][SEQ_OP_STOP](track);
        track->jumped = 1;
    }
}

void SeqOpNop(SeqTrack *track)
{
}

void SeqUpdateTracks(void)
{
    static SeqTrack *track;
    static u8 left;
    static s32 i;
    static s32 op;
    u32 frac;

    if ((left = sPlayer->numActiveTracks) != 0) {
        for (i = sNumTracks, track = sTracks; i--; track++) {
            if (!track->active) {
                continue;
            }
            if (!track->stopped) {
                track->tickFrac += track->tickRate;
                frac = (u32)track->tickFrac >> 16;
                track->time += frac;
                track->ticks += frac;
                track->tickFrac &= 0xFFFF;
                if (track->timed && (u32)track->time >= (u32)track->endTime) {
                    gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                } else {
                    while ((u32)track->ticks >= (u32)track->delta && track->active && !track->stopped) {
                        track->ticks -= track->delta;
                        op = *track->cmd;
                        if (op >= SEQ_OP_PROGRAM && op < SEQ_OP_CALLBACK) {
                            gSeqDrivers[track->driver][op](track);
                            track->cmd = SeqReadVarLen(track->cmd += gSeqOpLengths[op], &track->delta);
                        } else if (op >= SEQ_OP_CALLBACK && op < SEQ_OP_END) {
                            gSeqControlOps[op - SEQ_OP_CALLBACK](track);
                            if (track->active && !track->jumped) {
                                track->cmd = SeqReadVarLen(track->cmd += gSeqOpLengths[op], &track->delta);
                            } else {
                                track->jumped = 0;
                            }
                        } else {
                            gSeqControlOps[SEQ_OP_SEQ_END - SEQ_OP_CALLBACK](track);
                        }
                    }
                }
            }
            if (--left == 0) {
                break;
            }
        }
    }
    gSeqDrivers[sTracks->driver][SEQ_DRV_UPDATE](sTracks);
}
