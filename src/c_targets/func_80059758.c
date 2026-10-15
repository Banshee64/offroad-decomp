/* ido: 5.3 -O2 -mips1 -Wab,-r4300_mul */
/* section: .bss 0x8008DE2C */
/* kmc-rodata: 0x80087C00 24 */
/* OFFROAD_TRAILING_ZERO_PADDING */
/*
 * Synth voice code (0x80059758-0x8005ABE4), one IDO 5.3 translation unit
 * built with the SDK's -Wab,-r4300_mul workaround: pending-note queue,
 * pitch from cents, voice start, bank setup, the per-frame voice update and
 * the synth track handlers. 8005A104 and 8005A2D4 depend on IDO -O2 knowing
 * (from earlier in this file) that func_80059758 and func_800598B0 leave
 * the handlers' function-local statics alone, so the file must stay whole.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef double f64;

typedef struct HandlerTrack HandlerTrack;

/* Instrument key region. */
typedef struct {
    u8 unk0;
    u8 volume;
    s8 pan;
    u8 unk3;
    u8 keybase;
    s8 detune;
    u8 unk6[2];
    s8 bendDown;
    s8 bendUp;
    u8 unkA[2];
    u16 decay;
    u8 unkE[4];
    u8 unk12;
} Region;

typedef struct {
    u8 unk0[0x14];
    s32 pitch;
} Wave;

/* Synth voice (0x14 bytes). */
typedef struct {
    u32 active : 1;
    u32 attack : 1;
    u32 release : 1;
    u32 rest : 5;
    u8 unk1;
    u8 index;
    u8 track;
    u8 unk4;
    u8 key;
    u8 velocity;
    u8 unk7;
    Region *region;
    Wave *wave;
    u32 time;
} Voice;

/* Sequence track as seen by the synth (0x50 bytes). */
typedef struct {
    u8 unk0[3];
    u8 unk3;
    u8 unk4[2];
    s16 bend;
    u8 unk8[4];
    u8 unkC;
    u8 volume;
    u8 pan;
    u8 unkF[0x41];
} SynthTrack;

typedef struct {
    s16 unk0;
    s16 unk2;
    u8 unk4;
} VoiceParams;

typedef struct {
    u8 unk0[0x1C];
} PVoice;

/* Sample table entry (0x18 bytes). */
typedef struct {
    s32 offset;
    u8 unk4[4];
    u8 type;
    u8 unk9;
    u8 unkA[2];
    void *unkC;
    s32 unk10;
    void *unk14;
} Sound;

typedef struct { u8 unk0[0x10]; } Env;
typedef struct { u8 unk0[0x30]; } Loop;
typedef struct { u8 unk0[0x108]; } Book;

typedef struct {
    u8 unk0[2];
    s16 nenvs;
    s16 nloops;
} BankHeader;

typedef struct {
    u8 unk0[4];
    s16 n4;
    u8 unk6[2];
    s16 n8;
    u8 unkA[2];
    s16 nsounds;
    u8 unkE[2];
    s16 n10;
    u8 unk12[6];
    u8 *data;
} Bank;

typedef struct {
    u32 *clock;
    u8 unk4[2];
    u8 nvoices;
    u8 unk7[0xD];
    Bank *bank;
    void *channels;
    SynthTrack *tracks;
    Voice *voices;
} Synth;


typedef struct {
    u8 unk0;
    u8 playing;
    s16 slot;
    u8 unk4;
    u8 refs;
    u8 unk6[0x12];
} SynthChannel;

extern u8 D_80084CDC;
extern u8 D_80084CE0;
extern u8 D_80084CE4;
extern s32 D_80084D00;
extern PVoice *D_8008B590;
extern Synth *D_8008DBA0;
extern SynthChannel *D_8008DBA4;
extern SynthTrack *D_8008DBA8;
extern Voice *D_8008DBAC;
extern s32 D_8008DBB0;
extern Bank *D_8008DBB4;
extern u32 *D_8008DBB8;
extern u8 *D_8008DBBC;
extern u32 D_8008DBC0;
extern Sound *D_8008DBC4;
extern u32 D_8008DBC8;
extern BankHeader *D_8008DBCC;
extern Env *D_8008DBD0;
extern Loop *D_8008DBD4;
extern Book *D_8008DBD8;
extern Env D_8008DBE0;
extern Loop D_8008DBF0;
extern s32 D_8008DE28;
extern s32 D_80084AFC;
extern void func_80057FCC(HandlerTrack *);
extern void func_8005A104(HandlerTrack *);
extern void func_8005AC94(Voice *);
extern void func_8005AF34(Voice *);
extern void func_8005CBA0(s32, PVoice *, VoiceParams *);
extern void func_8005CE00(s32, PVoice *, Wave *, f32, u32, s16, u8, s32);

typedef struct {
    s16 key;
    s16 channel;
    u8 velocity;
    u8 pan;
    u8 unk6[2];
    void *region;
    void *wave;
} PendingNote;

typedef struct {
    s32 count;
    s32 flags;
    PendingNote items[32];
} PendingList;

/* Sequence track (0x50 bytes) as seen by the synth handlers. */
struct HandlerTrack {
    u32 b31 : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 b27 : 1;
    u32 b26 : 1;
    u32 b25 : 1;
    u32 sustain : 1;
    u8 id;
    u8 channel;
    u8 unk3;
    s16 unk4;
    s16 bend;
    u8 unk8[4];
    u8 unkC;
    u8 volume;
    u8 pan;
    u8 unkF[2];
    u8 notes;
    u8 unk12[0x22];
    u8 *cmd;
    u8 unk38[0x18];
};


#define CMD16(p, i) ((p)[(i) + 1] << 8 | (p)[i])

extern s32 D_80084CE8;
extern PendingList *D_80084CEC;
extern f32 D_80084CF0;
extern f32 D_80087BF4;
extern f32 D_80087BF8;
extern void func_8005ADA8(Voice *, s32);
extern void func_8005AE6C(Voice *);
extern void func_8005CF00(s32, PVoice *, f32);
extern void func_8005CF90(s32, PVoice *, s16, s32);
extern void func_8005D050(s32, PVoice *, u8);

/* Remember a note that could not start yet. */
void func_80059758(HandlerTrack *track, s16 key, s16 channel, u8 velocity, u8 pan, Region *region, Wave *wave)
{
    if (D_80084CEC != 0 &&
        ((track->unk3 == 1 && (D_80084CEC->flags & 1)) || (track->unk3 == 0 && (D_80084CEC->flags & 2)))) {
        if (D_80084CEC->count < 32) {
            D_80084CEC->items[D_80084CEC->count].key = key;
            D_80084CEC->items[D_80084CEC->count].channel = channel;
            D_80084CEC->items[D_80084CEC->count].velocity = velocity;
            D_80084CEC->items[D_80084CEC->count].pan = pan;
            D_80084CEC->items[D_80084CEC->count].region = region;
            D_80084CEC->items[D_80084CEC->count].wave = wave;
            D_80084CEC->count++;
        }
    }
}

void func_80059894(s32 value)
{
    D_80084CE8 = value;
}

s32 func_800598A0(void)
{
    return D_80084CE8;
}

f32 func_800598B0(s32 n)
{
    f32 result = 1.0f;
    f32 base;

    if (n >= 0) {
        base = D_80087BF4;
    } else {
        base = D_80087BF8;
        n = -n;
    }
    while (n != 0) {
        if (n & 1) {
            result *= base;
        }
        base *= base;
        n >>= 1;
    }
    result *= D_80084CF0;
    return result;
}

/* Start a voice: work out pan, volume and pitch and key it on. */
void func_80059914(Voice *voice)
{
    static SynthTrack *track;
    static u32 volume;
    static s16 pan;
    static s32 cents;
    static VoiceParams params;
    static f32 pitch;
    static s32 decay;

    track = &D_8008DBA8[voice->track];
    if (D_80084CE4 != 0) {
        pan = track->pan + voice->region->pan - 0x40;
        if (pan >= 0x80) {
            pan = 0x7F;
        }
        if (pan < 0) {
            pan = 0;
        }
    } else {
        pan = 0x40;
    }
    if (track->unk3 == 0) {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * D_80084CDC) >> 13;
    } else {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * D_80084CE0) >> 13;
    }
    volume = (voice->region->unk12 * volume) >> 7;
    if (track->bend == 0) {
        cents = 0;
    } else if (track->bend > 0) {
        cents = voice->region->bendUp * track->bend * 0.0122;
    } else {
        cents = voice->region->bendDown * track->bend * 0.0122;
    }
    if (voice->unk4 >= 0 && voice->unk4 < 0x80) {
        params.unk0 = voice->unk4;
    } else {
        params.unk0 = 0x7F;
    }
    params.unk2 = 0;
    params.unk4 = 0;
    func_8005CBA0(D_80084D00, &D_8008B590[voice->index], &params);
    pitch = func_800598B0(voice->wave->pitch + cents + (voice->key - voice->region->keybase) * 100 - voice->region->detune);
    decay = voice->region->decay * 1000;
    func_8005CE00(D_80084D00, &D_8008B590[voice->index], voice->wave, pitch, volume, pan, track->unkC, decay);
}

/* Lay out the sample bank tables of `synth` and fix up their pointers. */
void func_80059C58(Synth *synth)
{
    static s32 i;

    D_8008DBA0 = synth;
    D_8008DBB8 = D_8008DBA0->clock;
    D_8008DBA4 = D_8008DBA0->channels;
    D_8008DBA8 = D_8008DBA0->tracks;
    D_8008DBAC = D_8008DBA0->voices;
    D_8008DBB4 = D_8008DBA0->bank;
    D_8008DBB0 = D_80084AFC;
    D_8008DBBC = D_8008DBB4->data;
    D_8008DBC0 = D_8008DBB4->n4 * 4 + (u32)D_8008DBBC;
    D_8008DBC0 = (D_8008DBC0 + 7) & ~7;
    D_8008DBC4 = (Sound *)(D_8008DBB4->n8 * 0x14 + D_8008DBC0);
    D_8008DBC4 = (Sound *)(((u32)D_8008DBC4 + 7) & ~7);
    D_8008DBC8 = D_8008DBB4->nsounds * 0x18 + (u32)D_8008DBC4;
    D_8008DBC8 = (D_8008DBC8 + 7) & ~7;
    D_8008DBCC = (BankHeader *)(D_8008DBB4->n10 * 4 + D_8008DBC8);
    D_8008DBCC = (BankHeader *)(((u32)D_8008DBCC + 7) & ~7);
    D_8008DBD0 = (Env *)((u32)D_8008DBCC + 8);
    D_8008DBD4 = (Loop *)(D_8008DBCC->nenvs * 0x10 + (u32)D_8008DBD0);
    D_8008DBD8 = (Book *)(D_8008DBCC->nloops * 0x30 + (u32)D_8008DBD4);
    for (i = 0; i < D_8008DBB4->nsounds; i++) {
        D_8008DBC4[i].offset += D_8008DE28;
        D_8008DBC4[i].unk9 = 1;
        D_8008DBC4[i].unk14 = D_8008DBC4[i].unkC;
        if (D_8008DBC4[i].type == 1) {
            if (D_8008DBC4[i].unk10 != -1) {
                D_8008DBC4[i].unkC = &D_8008DBD0[D_8008DBC4[i].unk10];
            } else {
                D_8008DBC4[i].unkC = &D_8008DBE0;
            }
        } else {
            if (D_8008DBC4[i].unk10 != -1) {
                D_8008DBC4[i].unkC = &D_8008DBD4[D_8008DBC4[i].unk10];
            } else {
                D_8008DBC4[i].unkC = &D_8008DBF0;
            }
            D_8008DBC4[i].unk10 = (s32)&D_8008DBD8[i];
        }
    }
}

void func_80059F1C(s32 arg0)
{
}

/* Per-frame voice update: finish attacks and releases that have run out. */
void func_80059F24(s32 arg0)
{
    static s32 count;
    static s32 i;
    static Voice *voice;

    count = D_8008DBA0->nvoices;
    if (count != 0) {
        for (i = D_8008DBB0, voice = D_8008DBAC; i--; voice++) {
            if (!voice->active) {
                continue;
            }
            if (voice->attack && voice->time < *D_8008DBB8) {
                func_8005AC94(voice);
            } else if (voice->release && voice->time + voice->region->decay < *D_8008DBB8) {
                func_8005AF34(voice);
            }
            if (--count == 0) {
                break;
            }
        }
    }
}

void func_8005A05C(s32 arg0)
{
}

void func_8005A064(s32 arg0)
{
}

/* Track note-off handler for synth tracks. */
void func_8005A06C(HandlerTrack *track)
{
    static SynthChannel *chan;

    chan = &D_8008DBA4[track->channel];
    func_8005A104(track);
    if (track->notes != 0) {
        track->b28 = 1;
        if (--chan->refs == 0) {
            chan->playing = 0;
        }
    } else {
        func_80057FCC(track);
    }
}

/* Stop every voice of `track`, retriggering held notes when enabled. */
void func_8005A104(HandlerTrack *track)
{
    static s32 count;
    static s32 i;
    static Voice *voice;
    static SynthChannel *chan;

    count = track->notes;
    if (count != 0) {
        for (i = D_8008DBB0, voice = D_8008DBAC; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (D_80084CEC != 0 && !voice->attack && voice->unk7 == 0) {
                        chan = &D_8008DBA4[track->channel];
                        func_80059758(track, chan->slot, voice->track, voice->key, voice->velocity, voice->region, voice->wave);
                    }
                    func_8005ADA8(voice, D_80084CE8);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

void func_8005A2A8(HandlerTrack *track)
{
    static s16 value;

    track->unk4 = value = CMD16(track->cmd, 1);
}

void func_8005A2CC(HandlerTrack *track)
{
}

/* Pitch bend: retune every voice of the track. */
void func_8005A2D4(HandlerTrack *track)
{
    static s32 count;
    static s32 i;
    static Voice *voice;
    static s16 bend;
    static f32 pitch;
    static s32 cents;

    bend = CMD16(track->cmd, 1);
    if (bend == track->bend) {
        return;
    }
    track->bend = bend;
    count = track->notes;
    if (count != 0) {
        for (i = D_8008DBB0, voice = D_8008DBAC; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (track->bend == 0) {
                        cents = 0;
                    } else if (track->bend > 0) {
                        cents = voice->region->bendUp * track->bend * 0.0122;
                    } else {
                        cents = voice->region->bendDown * track->bend * 0.0122;
                    }
                    pitch = func_800598B0(voice->wave->pitch + cents + (voice->key - voice->region->keybase) * 100 - voice->region->detune);
                    func_8005CF00(D_80084D00, &D_8008B590[voice->index], pitch);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

void func_8005A578(HandlerTrack *track)
{
}

void func_8005A580(HandlerTrack *track)
{
}

/* Track volume. */
void func_8005A588(HandlerTrack *track)
{
    static s32 count;
    static s32 i;
    static u32 volume;
    static Voice *voice;
    static u8 value;

    value = track->cmd[1];
    if (track->volume == value) {
        return;
    }
    track->volume = value;
    count = track->notes;
    if (count != 0) {
        for (i = D_8008DBB0, voice = D_8008DBAC; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (track->unk3 == 0) {
                        volume = (u32)(voice->velocity * voice->region->volume * track->volume * D_80084CDC) >> 13;
                    } else {
                        volume = (u32)(voice->velocity * voice->region->volume * track->volume * D_80084CE0) >> 13;
                    }
                    func_8005CF90(D_80084D00, &D_8008B590[voice->index], volume, 1000);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

/* Track pan. */
void func_8005A7AC(HandlerTrack *track)
{
    static s32 count;
    static s32 i;
    static Voice *voice;
    static s16 pan;
    static u8 value;

    value = track->cmd[1];
    if (track->pan == value) {
        return;
    }
    track->pan = value;
    if (D_80084CE4 != 0) {
        count = track->notes;
        if (count != 0) {
            for (i = D_8008DBB0, voice = D_8008DBAC; i--; voice++) {
                if (voice->active) {
                    if (voice->track == track->id) {
                        pan = track->pan + voice->region->pan - 0x40;
                        if (pan >= 0x80) {
                            pan = 0x7F;
                        }
                        if (pan < 0) {
                            pan = 0;
                        }
                        func_8005D050(D_80084D00, &D_8008B590[voice->index], pan);
                        if (--count == 0) {
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* Sustain pedal: on release, let go of held voices. */
void func_8005A950(HandlerTrack *track)
{
    static u8 count;
    static u8 i;
    static Voice *voice;

    if (track->cmd[1] == 0) {
        count = track->notes;
        track->sustain = 1;
        if (count != 0) {
            voice = D_8008DBAC;
            i = D_8008DBB0;
            while (i--) {
                if (voice->active && !voice->attack && voice->track == track->id && voice->unk7 != 0) {
                    voice->unk7 = 0;
                    func_8005AE6C(voice);
                    if (--count == 0) {
                        return;
                    }
                }
                voice++;
            }
        }
    } else {
        track->sustain = 0;
    }
}

/* Track reverb/effect send. */
void func_8005AA88(HandlerTrack *track)
{
    static s32 count;
    static s32 i;
    static Voice *voice;
    static u8 value;

    value = track->cmd[1];
    if (track->unkC == value) {
        return;
    }
    track->unkC = value;
    count = track->notes;
    if (count != 0) {
        voice = D_8008DBAC;
        i = D_8008DBB0;
        while (i--) {
            if (voice->active && voice->track == track->id) {
                func_8005D050(D_80084D00, &D_8008B590[voice->index], value);
                if (--count == 0) {
                    return;
                }
            }
            voice++;
        }
    }
}

void func_8005ABDC(HandlerTrack *track)
{
}
