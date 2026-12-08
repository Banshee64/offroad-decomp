/* ido: 5.3 */
/* section: .bss 0x8008DAE0 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/*
 * Sequence player object (0x80057DB0-0x80059600, one IDO 5.3 source file):
 * command stubs, the variable-length quantity helpers, the per-opcode track
 * handlers and the per-frame track update. It must stay one translation
 * unit: IDO -O2 knows SeqReadVarLen does not touch the update loop's
 * function-local statics, so 8005925C keeps them in registers across calls.
 */

extern u8 D_80084B0F;
extern u8 D_80084B13;
extern u8 D_80084B17;
extern u8 D_80084C74;
extern SeqTrack *D_80084C78;
extern SeqInstance *D_80084C7C;
extern SeqPlayer *D_80084C80;

/* Sequence command bytes. */
typedef struct {
    u8 op;
    u8 arg1;
    u8 arg2;
    u8 arg3;
    u8 arg4;
} SeqCmd;

#define CMD(t) ((SeqCmd *)(t)->cmd)
#define CMD16(p, i) ((p)[(i) + 1] << 8 | (p)[i])

void func_80057DB0(s32 handle, s32 arg1, s32 arg2)
{
    SeqIsLoaded(handle);
}

void func_80057DD4(s32 arg0, s32 arg1)
{
    SeqIsOpen();
}

void func_80057DF8(s32 handle, s32 arg1, s32 arg2)
{
    if (SeqIsLoaded(handle) != 0) {
        SeqIsLoaded(arg1);
    }
}

/* Read a MIDI-style variable-length quantity. */
u8 *SeqReadVarLen(u8 *p, s32 *out)
{
    static s32 value;
    static u8 c;

    value = *p++;
    if (value & 0x80) {
        value &= 0x7F;
        do {
            c = *p;
            value = (c & 0x7F) + (value << 7);
            p++;
        } while (c & 0x80);
    }
    *out = value;
    return p;
}

/* Write a variable-length quantity. */
u8 *SeqWriteVarLen(u8 *p, u32 value)
{
    u8 *q;
    u8 buf[8];

    buf[0] = value & 0x7F;
    q = &buf[1];
    value >>= 7;
    while (value != 0) {
        *q = (value & 0x7F) | 0x80; value >>= 7;
        q++;
    }
    q--;
    for (;;) {
        *p++ = *q;
        if (!(*q & 0x80)) {
            break;
        }
        q--;
    }
    return p;
}

/* Length of a value written as a variable-length quantity. */
u8 SeqVarLenSize(u32 value)
{
    u8 *p;
    u8 *q;
    u8 buf[4];
    u8 out[16];

    p = out;

    buf[0] = value & 0x7F;
    q = &buf[1];
    value >>= 7;
    while (value != 0) {
        *q = (value & 0x7F) | 0x80; value >>= 7;
        q++;
    }
    q--;
    for (;;) {
        *p++ = *q;
        if (!(*q & 0x80)) {
            break;
        }
        q--;
    }
    return p - out;
}

void SeqNullInit(SeqPlayer *player)
{
    D_80084C80 = player;
    D_80084C78 = D_80084C80->tracks;
    D_80084C7C = D_80084C80->instances;
    D_80084C74 = gSeqMaxTracks;
}

void SeqNullExit(s32 arg0)
{
}

void SeqNullUpdate(s32 arg0)
{
}

void func_80057FBC(s32 arg0)
{
}

void func_80057FC4(s32 arg0)
{
}

void SeqNullStop(SeqTrack *note)
{
    static SeqInstance *inst;
    static u8 *id;
    static s32 i;

    inst = &D_80084C80->instances[note->instance];
    if (!note->stopped) {
        note->stopped = 1;
        if (--inst->numPlaying == 0) {
            inst->state = SEQ_STATE_STOPPED;
        }
    }
    if (!note->held) {
        i = D_80084C80->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id == note->id) {
                *id++ = SEQ_NO_TRACK;
                break;
            }
            id++;
        }
        note->active = 0;
        D_80084C80->numActiveTracks--;
        if (--inst->numTracks == 0) {
            inst->active = 0;
            D_80084C80->numActive--;
        }
    }
    note->timed = 0;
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

    n = D_80084C80->numCallbacks;
    if (n != 0) {
        hook = D_80084C80->callbacks;
        i = D_80084B17;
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

    counter = &(track->instance + D_80084C7C)->gates[CMD(track)->arg1];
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

    counter = &(track->instance + D_80084C7C)->counters[CMD(track)->arg1];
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
        counter = (track->instance + D_80084C7C)->gates;
        i = D_80084B0F;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->instance + D_80084C7C)->gates[which];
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
        counter = (track->instance + D_80084C7C)->counters;
        i = D_80084B13;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->instance + D_80084C7C)->counters[which];
        *counter = 0xFF;
    }
}

void SeqOpSetCounter(SeqTrack *track)
{
    static u8 *counter;

    counter = &(track->instance + D_80084C7C)->counters[CMD(track)->arg1];
    *counter = CMD(track)->arg2;
}

void SeqOpSeqTempo(SeqTrack *track)
{
    static s16 i;
    static u8 n;
    static u8 *id;
    static SeqTrack *other;
    static SeqInstance *inst;

    inst = track->instance + D_80084C7C;
    i = D_80084C80->bank->sequences[inst->seqId].numTracks;
    n = inst->numTracks;
    id = inst->tracks;
    while (i--) {
        if (*id != SEQ_NO_TRACK) {
            other = &D_80084C78[*id];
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
        inst = track->instance + D_80084C7C;
        i = D_80084C80->bank->sequences[inst->seqId].numTracks;
        n = inst->numTracks;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &D_80084C78[*id];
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
        inst = track->instance + D_80084C7C;
        i = D_80084C80->bank->sequences[inst->seqId].numTracks;
        n = inst->numTracks;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &D_80084C78[*id];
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

    inst = track->instance + D_80084C7C;
    i = D_80084C80->bank->sequences[inst->seqId].numTracks;
    n = inst->numTracks;
    id = inst->tracks;
    while (i--) {
        if (*id != SEQ_NO_TRACK) {
            other = &D_80084C78[*id];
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
        inst = &D_80084C80->instances[track->instance];
        n = inst->numTracks;
        i = D_80084C80->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &D_80084C78[*id];
                gSeqDrivers[other->driver][SEQ_OP_STOP](other);
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    } else {
        inst = &D_80084C80->instances[track->instance];
        n = inst->numTracks;
        i = D_80084C80->tracksPerInstance;
        id = inst->tracks;
        while (i--) {
            if (*id != SEQ_NO_TRACK) {
                other = &D_80084C78[*id];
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
    static s32 c;
    u32 frac;

    if ((left = D_80084C80->numActiveTracks) != 0) {
        for (i = D_80084C74, track = D_80084C78; i--; track++) {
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
                        c = *track->cmd;
                        if (c >= SEQ_OP_PROGRAM && c < SEQ_OP_CALLBACK) {
                            gSeqDrivers[track->driver][c](track);
                            track->cmd = SeqReadVarLen(track->cmd += gSeqOpLengths[c], &track->delta);
                        } else if (c >= SEQ_OP_CALLBACK && c < SEQ_OP_END) {
                            gSeqControlOps[c - SEQ_OP_CALLBACK](track);
                            if (track->active && !track->jumped) {
                                track->cmd = SeqReadVarLen(track->cmd += gSeqOpLengths[c], &track->delta);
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
    gSeqDrivers[D_80084C78->driver][SEQ_DRV_UPDATE](D_80084C78);
}
