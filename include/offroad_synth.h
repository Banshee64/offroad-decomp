#ifndef OFFROAD_SYNTH_H
#define OFFROAD_SYNTH_H

/*
 * Synth driver (0x80059600-0x8005B570): driver 1 of the sequencer. It turns
 * the note commands of a track into SDK synthesizer voices.
 *
 * A program is a list of regions. Each region covers a range of keys and
 * gives the sample, tuning and envelope for them, so one note starts a voice
 * for every region that covers its key. Envelope times are in milliseconds.
 */
#include "offroad_audio.h"

/* Instrument file contents: this header, then the tables in order. */
typedef struct SynthBankInfo {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s16 numPrograms;
    /* 0x06 */ s16 programSize;
    /* 0x08 */ s16 numRegions;
    /* 0x0A */ s16 regionSize;
    /* 0x0C */ s16 numSounds;
    /* 0x0E */ s16 soundSize;
    /* 0x10 */ s16 num10; /* table of 4-byte entries; empty in this game */
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s32 loopDataSize;
    /* 0x18 */ u8 *data; /* not in the file */
} SynthBankInfo;

typedef struct {
    /* 0x00 */ u8 numRegions;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 firstRegion;
} SynthProgram; /* 0x04 */

typedef struct {
    /* 0x00 */ u8 priority;
    /* 0x01 */ u8 volume;
    /* 0x02 */ s8 pan; /* 0x40 is the centre */
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 rootKey;
    /* 0x05 */ s8 detune; /* cents */
    /* 0x06 */ u8 minKey;
    /* 0x07 */ u8 maxKey;
    /* 0x08 */ s8 bendDown; /* pitch bend range */
    /* 0x09 */ s8 bendUp;
    /* 0x0A */ s16 sound;
    /* 0x0C */ u16 attackTime;
    /* 0x0E */ u16 decayTime;
    /* 0x10 */ u16 releaseTime;
    /* 0x12 */ u8 attackLevel;
    /* 0x13 */ u8 decayLevel;
} SynthRegion; /* 0x14 */

enum { SYNTH_SOUND_ADPCM = 0, SYNTH_SOUND_RAW16 = 1 };

/* Sample header: an SDK ALWaveTable plus its tuning. In the file, `loop`
 * holds the pitch and `book` the loop number (-1 for none); SynthInit moves
 * them into place. */
typedef struct {
    /* 0x00 */ s32 base;
    /* 0x04 */ s32 len;
    /* 0x08 */ u8 type;
    /* 0x09 */ u8 flags;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ void *loop;
    /* 0x10 */ s32 book;
    /* 0x14 */ s32 pitch; /* cents */
} SynthSound; /* 0x18 */

typedef struct { u8 unk0[0x10]; } SynthRawLoop;
typedef struct { u8 unk0[0x30]; } SynthAdpcmLoop;
typedef struct { u8 unk0[0x108]; } SynthAdpcmBook;

/* Start of the loop data, which holds the raw loops, then the ADPCM loops,
 * then one book per sound. */
typedef struct {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 numRawLoops;
    /* 0x04 */ s16 numAdpcmLoops;
    /* 0x06 */ u8 unk6[2];
} SynthLoopHeader; /* 0x08 */

typedef struct SynthVoice {
    /* 0x00 */ u32 active : 1;
    u32 releasing : 1;
    u32 attacking : 1;
    u32 rest : 5;
    /* 0x01 */ u8 unk1; /* set to 1 by SeqOpen */
    /* 0x02 */ u8 index;
    /* 0x03 */ u8 track;
    /* 0x04 */ u8 priority;
    /* 0x05 */ u8 key;
    /* 0x06 */ u8 velocity;
    /* 0x07 */ u8 sustained; /* note ended, held by the sustain pedal */
    /* 0x08 */ SynthRegion *region;
    /* 0x0C */ SynthSound *sound;
    /* 0x10 */ u32 time; /* start time, or end time when releasing */
} SynthVoice; /* 0x14 */

/* Voice to restart when a paused sequence resumes. */
typedef struct {
    /* 0x00 */ s16 seqId;
    /* 0x02 */ s16 track;
    /* 0x04 */ u8 key;
    /* 0x05 */ u8 velocity;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ SynthRegion *region; /* null once restarted */
    /* 0x0C */ SynthSound *sound;
} SynthSavedVoice; /* 0x10 */

#define SYNTH_MAX_SAVED 32

/* SynthSaveList.flags */
enum { SYNTH_SAVE_MUSIC = 1, SYNTH_SAVE_EFFECTS = 2 };

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 flags;
    /* 0x08 */ SynthSavedVoice voices[SYNTH_MAX_SAVED];
} SynthSaveList; /* 0x208 */

extern s32 D_80084B20;
extern u8 D_80084CE4;
extern s32 D_80084CE8;
extern SynthSaveList *D_80084CEC;
extern f32 D_80084CF0;
extern f32 D_80087BF0;
extern f32 D_80087BF4;
extern f32 D_80087BF8;
extern SeqPlayer *D_8008DBA0;
extern SeqInstance *D_8008DBA4;
extern SeqTrack *D_8008DBA8;
extern SynthVoice *D_8008DBAC;
extern s32 D_8008DBB0;
extern SynthBankInfo *D_8008DBB4;
extern u32 *D_8008DBB8;
extern SynthProgram *D_8008DBBC;
extern SynthRegion *D_8008DBC0;
extern SynthSound *D_8008DBC4;
extern u32 D_8008DBC8;
extern SynthLoopHeader *D_8008DBCC;
extern SynthRawLoop *D_8008DBD0;
extern SynthAdpcmLoop *D_8008DBD4;
extern SynthAdpcmBook *D_8008DBD8;
extern SynthRawLoop D_8008DBE0;
extern SynthAdpcmLoop D_8008DBF0;
extern SynthSaveList D_8008DC20;
extern s32 D_8008DE28;

#define gSynthDecayEnabled D_80084B20
#define gSynthStereo D_80084CE4
#define gSynthRelease D_80084CE8        /* milliseconds */
#define gSynthSaving D_80084CEC         /* null unless saving voices */
#define gSynthPitchScale D_80084CF0     /* 22050 / output rate */
#define gSynthBaseRate D_80087BF0       /* 22050 */
#define gSynthCentUp D_80087BF4         /* 2^(1/1200) */
#define gSynthCentDown D_80087BF8       /* 2^(-1/1200) */
#define gSynthPlayer D_8008DBA0
#define gSynthInstances D_8008DBA4
#define gSynthTracks D_8008DBA8
#define gSynthVoices D_8008DBAC
#define gSynthNumVoices D_8008DBB0
#define gSynthBank D_8008DBB4
#define gSynthClock D_8008DBB8
#define gSynthPrograms D_8008DBBC
#define gSynthRegions D_8008DBC0
#define gSynthSounds D_8008DBC4
#define gSynthTable10 D_8008DBC8
#define gSynthLoopHeader D_8008DBCC
#define gSynthRawLoops D_8008DBD0
#define gSynthAdpcmLoops D_8008DBD4
#define gSynthAdpcmBooks D_8008DBD8
#define gSynthNoRawLoop D_8008DBE0
#define gSynthNoAdpcmLoop D_8008DBF0
#define gSynthSaveList D_8008DC20
#define gSynthWaveBase D_8008DE28

/* Settings */
#define SynthGetStereo func_800534D4
#define SynthSetStereo func_800534E4
#define SynthSetOutputRate func_80059600
#define SynthSetWaveBase func_80059638

/* Voices */
#define SynthSaveVoice func_80059758
#define SynthCentsToPitch func_800598B0
#define SynthKeyOn func_80059914
#define SynthStartVoice func_8005ABE4
#define SynthFreeVoice func_8005AC94
#define SynthFadeVoice func_8005ADA8
#define SynthReleaseVoice func_8005AE6C
#define SynthEndAttack func_8005AF34
#define SynthPlayRegion func_8005B0A8

/* Driver functions, in opcode order */
#define SynthInit func_80059C58
#define SynthExit func_80059F1C
#define SynthUpdate func_80059F24
#define SynthDriver3 func_8005A05C
#define SynthDriver4 func_8005A064
#define SynthStop func_8005A06C
#define SynthSilence func_8005A104
#define SynthProgramChange func_8005A2A8
#define SynthOp08 func_8005A2CC
#define SynthPitchBend func_8005A2D4
#define SynthOp0A func_8005A578
#define SynthOp0B func_8005A580
#define SynthVolume func_8005A588
#define SynthPan func_8005A7AC
#define SynthSustain func_8005A950
#define SynthReverb func_8005AA88
#define SynthOp10 func_8005ABDC
#define SynthNoteOn func_8005B2E4
#define SynthNoteOff func_8005B464

extern void SynthKeyOn(SynthVoice *voice);
extern void SynthStartVoice(SynthVoice *voice, SeqTrack *track, SynthRegion *region, SynthSound *sound, u8 key,
                            u8 velocity);
extern void SynthFreeVoice(SynthVoice *voice);
extern void SynthFadeVoice(SynthVoice *voice, s32 time);
extern void SynthReleaseVoice(SynthVoice *voice);
extern void SynthEndAttack(SynthVoice *voice);
extern void SynthPlayRegion(SeqTrack *track, SynthRegion *region, SynthSound *sound, u8 key, u8 velocity);
extern void SeqNullStop(SeqTrack *track);

#endif
