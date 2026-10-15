/* ido: 5.3 -O2 -mips1 -Wab,-r4300_mul */
/* section: .bss 0x8008DED4 */
/* OFFROAD_TRAILING_ZERO_PADDING */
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
    u8 lokey;
    u8 hikey;
    s8 bendDown;
    s8 bendUp;
    s16 sound;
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



typedef struct { u8 op; u8 arg1; u8 arg2; } SeqCmd;

/* Program table entry (4 bytes at D_8008DBBC). */
typedef struct {
    u8 nzones;
    u8 unk1;
    s16 first;
} Program;

extern Voice *D_8008DBAC;
extern s32 D_8008DBB0;
extern Program *D_8008DBBC;
extern Region *D_8008DBC0;
extern Wave *D_8008DBC4;
extern s32 func_8005ABE4(Voice *, HandlerTrack *, Region *, Wave *, u8, u8);
extern void func_8005AC94(Voice *);
extern void func_8005AE6C(Voice *);

/* Find a voice for a new note: a free one, else steal the best candidate. */
void func_8005B0A8(HandlerTrack *track, Region *region, Wave *wave, u8 key, u8 velocity)
{
    static s32 i;
    static s32 found;
    static Voice *voice;
    static Voice *best;
    static s32 prio;
    static u32 oldest;

    oldest = -1;
    prio = 0x100;
    best = 0;
    found = 0;
    i = D_8008DBB0;
    voice = D_8008DBAC;
    while (i--) {
        if (!voice->active) {
            func_8005ABE4(voice, track, region, wave, key, velocity);
            found = 0;
            break;
        }
        if (region->unk0 >= voice->unk4) {
            if (voice->unk4 < prio) {
                oldest = voice->time;
                found = 1;
                prio = voice->unk4;
                best = voice;
            } else if (voice->attack) {
                if (best->attack) {
                    if (voice->time < oldest) {
                        found = 1;
                        prio = voice->unk4;
                        oldest = voice->time;
                        best = voice;
                    }
                } else {
                    oldest = voice->time;
                    found = 1;
                    prio = voice->unk4;
                    best = voice;
                }
            } else if (!best->attack) {
                if (voice->time < oldest) {
                    found = 1;
                    prio = voice->unk4;
                    oldest = voice->time;
                    best = voice;
                }
            }
        }
        voice++;
    }
    if (found) {
        func_8005AC94(best);
        func_8005ABE4(best, track, region, wave, key, velocity);
    }
}

/* Note on: start a voice for every key zone of the program that covers the key. */
void func_8005B2E4(HandlerTrack *track)
{
    static s32 n;
    static u8 key;
    static u8 velocity;
    static u8 count;
    static Program *program;
    static Region *zone;
    static Wave *sound;

    key = track->cmd[1];
    velocity = track->cmd[2];
    program = &D_8008DBBC[track->unk4];
    count = program->nzones;
    for (n = 0; count--; n++) {
        zone = &D_8008DBC0[program->first + n];
        sound = &D_8008DBC4[zone->sound];
        if (key >= zone->lokey && zone->hikey >= key) {
            func_8005B0A8(track, zone, sound, key, velocity);
        }
    }
}

/* Note off: release (or mark for release under sustain) the key's voices. */
void func_8005B464(HandlerTrack *track)
{
    static s32 i;
    static Voice *voice;

    voice = D_8008DBAC;
    i = D_8008DBB0;
    while (i--) {
        if (voice->active && !voice->attack && voice->key == ((SeqCmd *)track->cmd)->arg1 && voice->track == track->id) {
            if (track->sustain) {
                func_8005AE6C(voice);
            } else {
                voice->unk7 = 1;
            }
        }
        voice++;
    }
}
