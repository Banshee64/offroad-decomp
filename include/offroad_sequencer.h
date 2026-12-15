#ifndef OFFROAD_SEQUENCER_H
#define OFFROAD_SEQUENCER_H

/*
 * Music and sound-effect sequencer (0x80051030-0x80059600) and sequence
 * loader (0x8005B570-0x8005C290).
 *
 * The sound data is three files in ROM:
 *   "SN64"  instruments: programs, regions and sample headers (SynthBankInfo)
 *   "SSEQ"  sequences, each made of one or more tracks
 *   samples (no header); see SynthSetWaveBase
 *
 * Starting a sequence claims a SeqInstance and one SeqTrack per track.
 * SeqUpdateTracks runs every active track 120 times a second and passes its
 * commands to the track's driver. Driver 1 is the synth (offroad_synth.h).
 *
 * Requests from the game are queued (SeqQueueCommand/SeqQueueArgs) and run at
 * the start of the next update by SeqRunCommands.
 *
 * Ways to refer to a playing sequence:
 *   seqId   index in the SSEQ file
 *   tag     number chosen by the game when it starts the sequence
 *   handle  instance index + 1, returned by SeqStart; most Handle functions
 *           need one from SeqOpenHandle, whose instance is held
 *
 * Build scripts and objects keep the address-based symbol names, so the
 * readable names at the end of this file are aliases for them.
 */
#include "offroad_types.h"

typedef float f32;

struct SynthBankInfo; /* offroad_synth.h */
struct SynthVoice;

/* Track commands. Operands are little-endian. */
enum {
    /* Driver entry points; not used in track data. */
    SEQ_DRV_INIT = 0,
    SEQ_DRV_EXIT = 1,
    SEQ_DRV_UPDATE = 2,
    SEQ_OP_STOP = 5,
    SEQ_OP_SILENCE = 6,
    /* Commands handled by the track's driver. */
    SEQ_OP_PROGRAM = 0x07,
    SEQ_OP_08 = 0x08,
    SEQ_OP_PITCH_BEND = 0x09,
    SEQ_OP_0A = 0x0A,
    SEQ_OP_0B = 0x0B,
    SEQ_OP_VOLUME = 0x0C,
    SEQ_OP_PAN = 0x0D,
    SEQ_OP_SUSTAIN = 0x0E,
    SEQ_OP_REVERB = 0x0F,
    SEQ_OP_10 = 0x10,
    SEQ_OP_NOTE_ON = 0x11,
    SEQ_OP_NOTE_OFF = 0x12,
    /* Commands handled by the sequencer (gSeqControlOps). */
    SEQ_OP_CALLBACK = 0x13,
    SEQ_OP_GATE_JUMP = 0x14,
    SEQ_OP_COUNTER_JUMP = 0x15,
    SEQ_OP_RESET_GATES = 0x16,
    SEQ_OP_RESET_COUNTERS = 0x17,
    SEQ_OP_SET_COUNTER = 0x18,
    SEQ_OP_SEQ_TEMPO = 0x19,
    SEQ_OP_SEQ_CALL = 0x1A,
    SEQ_OP_SEQ_JUMP = 0x1B,
    SEQ_OP_SEQ_RETURN = 0x1C,
    SEQ_OP_SEQ_END = 0x1D,
    SEQ_OP_TRACK_TEMPO = 0x1E,
    SEQ_OP_TRACK_CALL = 0x1F,
    SEQ_OP_TRACK_JUMP = 0x20,
    SEQ_OP_TRACK_RETURN = 0x21,
    SEQ_OP_TRACK_END = 0x22,
    SEQ_OP_NOP = 0x23,
    SEQ_OP_END = 0x24
};

/* Queued requests (index into the table at D_80084B40). */
enum {
    SEQ_CMD_STOP_ALL = 0,
    SEQ_CMD_STOP = 1,
    SEQ_CMD_EFFECT_VOLUME = 2,
    SEQ_CMD_MUSIC_VOLUME = 3,
    SEQ_CMD_TRACK_CONTROL = 4,
    SEQ_CMD_TRACK_NOTE_ON = 5,
    SEQ_CMD_PAUSE = 6,
    SEQ_CMD_RESUME = 7,
    SEQ_CMD_PAUSE_ALL = 8,
    SEQ_CMD_RESUME_ALL = 9,
    SEQ_CMD_STOP_TAG = 10,
    SEQ_CMD_UPDATE_TAG = 11,
    SEQ_CMD_STOP_ALL_RELEASE = 12,
    SEQ_CMD_STOP_RELEASE = 13,
    SEQ_CMD_STOP_TAG_RELEASE = 14
};

/* SeqTrack.soundClass: picks the master volume. */
enum { SEQ_CLASS_EFFECT = 0, SEQ_CLASS_MUSIC = 1 };

/* SeqInstance.state */
enum { SEQ_STATE_STOPPED = 0, SEQ_STATE_PLAYING = 1 };

/* Returned by SeqGetTagState. */
enum { SEQ_TAG_NONE = 1, SEQ_TAG_STOPPED = 2, SEQ_TAG_PLAYING = 3 };

/* Entry of SeqInstance.tracks with no track. */
#define SEQ_NO_TRACK 0xFF

/* SeqTrackParams.flags: which members are used. */
enum {
    SEQ_PARAM_VOLUME = 0x001,
    SEQ_PARAM_PAN = 0x002,
    SEQ_PARAM_PROGRAM = 0x004,
    SEQ_PARAM_PITCH_BEND = 0x008,
    SEQ_PARAM_MUTE_GROUP = 0x010,
    SEQ_PARAM_TEMPO = 0x020,
    SEQ_PARAM_DURATION = 0x040,
    SEQ_PARAM_LOOP = 0x080,
    SEQ_PARAM_REVERB = 0x100
};

/* Overrides for a track's starting or current settings. */
typedef struct {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 volume;
    /* 0x05 */ u8 pan;
    /* 0x06 */ s16 program;
    /* 0x08 */ s16 pitchBend;
    /* 0x0A */ u8 muteGroup;
    /* 0x0B */ u8 reverb;
    /* 0x0C */ u16 tempo;
    /* 0x0E */ u8 padE[2];
    /* 0x10 */ s32 duration;
} SeqTrackParams; /* 0x14 */

/* Track header in the sequence file. */
typedef struct {
    /* 0x00 */ u8 soundClass;
    /* 0x01 */ u8 reverb;
    /* 0x02 */ s16 program;
    /* 0x04 */ s16 pitchBend;
    /* 0x06 */ u8 volume;
    /* 0x07 */ u8 pan;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 muteGroups;
    /* 0x0A */ s16 ticksPerBeat;
    /* 0x0C */ s16 tempo;
    /* 0x0E */ s16 numLabels;
    /* 0x10 */ s32 dataSize;
} SeqTrackHeader; /* 0x14 */

/* A loaded track: its header, label offsets and command data. */
typedef struct {
    /* 0x00 */ SeqTrackHeader *header;
    /* 0x04 */ s32 *labels;
    /* 0x08 */ u8 *data;
} SeqTrackData; /* 0x0C */

/* Sequence table entry; `tracks` is null until the sequence is loaded. */
typedef struct {
    /* 0x00 */ u16 numTracks;
    /* 0x02 */ u8 compression;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s32 size;
    /* 0x08 */ s32 offset;
    /* 0x0C */ SeqTrackData *tracks;
} SeqEntry; /* 0x10 */

/* Header of both SN64 and SSEQ files. */
typedef struct {
    /* 0x00 */ s32 magic;
    /* 0x04 */ s32 version; /* 2 */
    /* 0x08 */ u8 unk8[6];
    /* 0x0E */ u16 numSequences; /* SSEQ only */
    /* 0x10 */ u8 compression;   /* 0: none, else passed to SeqDecompress */
    /* 0x11 */ u8 unk11[3];
    /* 0x14 */ s32 compressedSize;
    /* 0x18 */ s32 size; /* SN64: instrument data; SSEQ: sequence table */
    /* 0x1C */ u8 unk1C[4];
} SeqFileHeader; /* 0x20 */

/* The SN64 header, followed by the table loaded from the SSEQ file. */
typedef struct {
    /* 0x00 */ SeqFileHeader header;
    /* 0x20 */ SeqEntry *sequences;
} SeqBank;

/* Read position in a ROM file. */
typedef struct {
    /* 0x00 */ s32 base;
    /* 0x04 */ s32 pos;
} RomFile;

enum { ROM_SEEK_SET = 0, ROM_SEEK_CUR = 1 };

/* Codes passed to the error callbacks. */
enum { SEQ_ERROR_OPEN = 1, SEQ_ERROR_READ = 2, SEQ_ERROR_SEEK = 3 };

/* SeqConfig.flags: which members SeqSetConfig uses. */
enum {
    SEQ_CONFIG_DMA_BUFFERS = 0x0001,
    SEQ_CONFIG_MAX_DMAS = 0x0002,
    SEQ_CONFIG_DMA_BUFFER_SIZE = 0x0004,
    SEQ_CONFIG_EXTRA_SAMPLES = 0x0008,
    SEQ_CONFIG_DMA_LAG = 0x0010,
    SEQ_CONFIG_VOICES = 0x0020,
    SEQ_CONFIG_UPDATES = 0x0040,
    SEQ_CONFIG_INSTANCES = 0x0080,
    SEQ_CONFIG_TRACKS = 0x0100,
    SEQ_CONFIG_GATES = 0x0200,
    SEQ_CONFIG_COUNTERS = 0x0400,
    SEQ_CONFIG_CALLBACKS = 0x0800,
    SEQ_CONFIG_TRACKS_PER_INSTANCE = 0x1000,
    SEQ_CONFIG_STACK_DEPTH = 0x2000
};

/* Limits for the audio manager, synth and sequencer. */
typedef struct {
    /* 0x00 */ s32 flags;
    /* 0x04 */ s32 numDmaBuffers;
    /* 0x08 */ s32 maxDmas;
    /* 0x0C */ s32 dmaBufferSize;
    /* 0x10 */ s32 extraSamples;
    /* 0x14 */ s32 dmaLag;
    /* 0x18 */ s32 maxVoices;
    /* 0x1C */ s32 maxUpdates;
    /* 0x20 */ s32 maxInstances;
    /* 0x24 */ s32 maxTracks;
    /* 0x28 */ s32 maxGates;
    /* 0x2C */ s32 maxCounters;
    /* 0x30 */ s32 maxCallbacks;
    /* 0x34 */ s32 tracksPerInstance;
    /* 0x38 */ s32 stackDepth;
} SeqConfig; /* 0x3C */

/* Command bytes at SeqTrack.cmd: the opcode, then its operands. */
typedef struct {
    /* 0x00 */ u8 op;
    /* 0x01 */ u8 arg1;
    /* 0x02 */ u8 arg2;
    /* 0x03 */ u8 arg3;
    /* 0x04 */ u8 arg4;
} SeqCmd;

/* A playing track. */
typedef struct SeqTrack {
    /* 0x00 */ u32 active : 1;
    u32 muted : 1;
    u32 held : 1;    /* stays allocated after it stops */
    u32 stopped : 1; /* skipped by SeqUpdateTracks */
    u32 timed : 1;   /* stops when time reaches endTime */
    u32 looped : 1;  /* restarts at SEQ_OP_TRACK_END */
    u32 jumped : 1;  /* the last command already set cmd and delta */
    u32 noSustain : 1;
    /* 0x01 */ u8 id;
    /* 0x02 */ u8 instance;
    /* 0x03 */ u8 soundClass;
    /* 0x04 */ s16 program;
    /* 0x06 */ s16 pitchBend;
    /* 0x08 */ s32 delta; /* ticks until cmd runs */
    /* 0x0C */ u8 reverb;
    /* 0x0D */ u8 volume;
    /* 0x0E */ u8 pan;
    /* 0x0F */ u8 muteGroups;
    /* 0x10 */ u8 driver; /* index into gSeqDrivers */
    /* 0x11 */ u8 numVoices;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s16 ticksPerBeat;
    /* 0x16 */ s16 tempo;
    /* 0x18 */ s16 numLabels;
    /* 0x1A */ s16 maxLabels;
    /* 0x1C */ s32 tickRate; /* ticks per update, 16.16 */
    /* 0x20 */ u32 tickFrac;
    /* 0x24 */ s32 ticks;    /* ticks since the last command */
    /* 0x28 */ u32 time;     /* ticks since the start */
    /* 0x2C */ s32 endTime;
    /* 0x30 */ u8 *data;
    /* 0x34 */ u8 *cmd;
    /* 0x38 */ s32 *labels;
    /* 0x3C */ u8 **stackBase;
    /* 0x40 */ u8 **stack;
    /* 0x44 */ u8 **stackEnd;
    /* 0x48 */ s32 dataSize;
    /* 0x4C */ s32 maxData;
} SeqTrack; /* 0x50 */

/* A playing sequence. */
typedef struct {
    /* 0x00 */ u32 active : 1;
    u32 held : 1;
    u32 pausePending : 1;
    u32 resumePending : 1;
    u32 stopPending : 1;
    u32 rest : 3;
    /* 0x01 */ u8 state;
    /* 0x02 */ s16 seqId;
    /* 0x04 */ u8 numTracks;
    /* 0x05 */ u8 numPlaying;
    /* 0x06 */ u8 volume;
    /* 0x07 */ u8 pan;
    /* 0x08 */ s32 tag;
    /* 0x0C */ u8 *tracks; /* track ids, or SEQ_NO_TRACK */
    /* 0x10 */ u8 *gates;
    /* 0x14 */ u8 *counters;
} SeqInstance; /* 0x18 */

/* Game callback run by SEQ_OP_CALLBACK. */
typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 id;
    /* 0x02 */ s16 value;
    /* 0x04 */ void (*func)(u8, s16);
} SeqCallback; /* 0x08 */

typedef struct {
    /* 0x00 */ u32 *clock; /* gSeqClock */
    /* 0x04 */ u8 numActive; /* active instances */
    /* 0x05 */ u8 numActiveTracks;
    /* 0x06 */ u8 numActiveVoices;
    /* 0x07 */ u8 numVoices;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 numCallbacks;
    /* 0x0A */ u8 tracksPerInstance;
    /* 0x0B */ u8 stackDepth;
    /* 0x0C */ SeqBank *bank;
    /* 0x10 */ SeqCallback *callbacks;
    /* 0x14 */ struct SynthBankInfo *info;
    /* 0x18 */ SeqInstance *instances;
    /* 0x1C */ SeqTrack *tracks;
    /* 0x20 */ struct SynthVoice *voices;
} SeqPlayer;

typedef void (*SeqTrackFunc)(SeqTrack *);
/* Driver entry point called with the whole player (SEQ_DRV_INIT / EXIT). */
typedef void (*SeqPlayerFunc)(SeqPlayer *);

extern SeqTrackFunc *D_80084AC0[];
extern s32 D_80084AA0;
extern s32 D_80084AA4;
extern s32 D_80084AA8;
extern s32 D_80084AAC;
extern s32 D_80084A74;
extern s32 D_80084A78;
extern s32 D_80084AE8;
extern s32 D_80084AEC;
extern s32 D_80084AF0;
extern s32 D_80084AF4;
extern u32 D_80084AF8;
extern u32 D_80084AFC;
extern s32 D_80084B00;
extern u32 D_80084B04;
extern u32 D_80084B08;
extern s32 D_80084B0C;
extern s32 D_80084B10;
extern s32 D_80084B14;
extern u32 D_80084B18;
extern s32 D_80084B1C;
extern s32 D_80084B24;
extern volatile s32 D_80084B2C;
extern s32 D_80084B30;
extern u8 D_80084B90[];
extern SeqTrackFunc D_80084C2C[];
extern SeqPlayer *D_8008B67C;
extern u8 D_80084CDC;
extern u8 D_80084CE0;

#define gSeqDrivers D_80084AC0          /* [SeqTrack.driver][opcode] */
#define gSeqInitialized D_80084A74
#define gSeqOpened D_80084A78

/* Limits; see SeqConfig */
#define gAudioNumDmaBuffers D_80084AE8
#define gAudioMaxDmas D_80084AEC
#define gAudioDmaBufferSize D_80084AF0
#define gAudioExtraSamples D_80084AF4
#define gAudioDmaLag D_80084AF8
#define gSynthMaxVoices D_80084AFC
#define gSynthMaxUpdates D_80084B00
#define gSeqMaxInstances D_80084B04
#define gSeqMaxTracks D_80084B08
#define gSeqMaxGates D_80084B0C         /* per instance */
#define gSeqMaxCounters D_80084B10      /* per instance */
#define gSeqMaxCallbacks D_80084B14
#define gSeqTracksPerInstance D_80084B18
#define gSeqStackDepth D_80084B1C

#define gSeqTimerStarted D_80084B24
#define gSeqClock D_80084B2C            /* milliseconds */
#define gSeqUpdatesEnabled D_80084B30
#define gSeqOpLengths D_80084B90        /* command size by opcode */
#define gSeqControlOps D_80084C2C       /* [opcode - SEQ_OP_CALLBACK] */
#define gSeqPlayer D_8008B67C
#define gSeqEffectVolume D_80084CDC
#define gSeqMusicVolume D_80084CE0
#define gSeqPatchCmd D_8008B690         /* command buffer for SeqSendControl */

/* Configuration and state */
#define SeqSetConfig func_80051030
#define SeqGetConfig func_800511F8
#define SeqReportError func_800512B0
#define SeqClearMemory func_800512E8
#define SeqSetErrorCallback func_80051310
#define SeqGetPlayer func_80051324
#define SeqIsInitialized func_80051334
#define SeqIsOpen func_80051358
#define SeqIsLoaded func_8005137C

/* Opening and closing the instrument file */
#define SeqStartTimer func_80051414
#define SeqStopTimer func_80051434
#define SeqInit func_80051454
#define SeqExit func_800514B8
#define SeqGetMemory func_80051534
#define SeqGetMemoryEnd func_80051544
#define SeqFreeMemory func_80051554
#define SeqClose func_800515A4
#define SeqGetMemorySize func_80051620
#define SeqOpen func_800518EC

/* Loading sequences from the SSEQ file */
#define SeqLoadReportError func_8005B570
#define SeqLoadSetErrorCallback func_8005B5A8
#define SeqGetNumSequences func_8005B5BC
#define SeqIsValidId func_8005B5CC
#define SeqFileOpen func_8005B5F8
#define SeqFileClose func_8005B668
#define SeqReadSequence func_8005B6BC
#define SeqGetTableSize func_8005BAD0
#define SeqLoadTable func_8005BB94
#define SeqCloseTable func_8005BD54
#define SeqGetLoadSize func_8005BD78
#define SeqLoad func_8005BE34
#define SeqUnload func_8005BEC0
#define SeqGetListLoadSize func_8005BF40
#define SeqLoadList func_8005BFB8
#define SeqUnloadList func_8005C064
#define SeqGetRangeLoadSize func_8005C0E0
#define SeqLoadRange func_8005C15C
#define SeqUnloadRange func_8005C20C

/* Starting a sequence */
#define SeqInitTrack func_80051EDC
#define SeqAttachTrackData func_800521A8
#define SeqStart func_8005221C
#define SeqPlay func_80052500
#define SeqPlayWithParams func_80052520
#define SeqGetState func_80052570
#define SeqPlayTagged func_80054010
#define SeqPlayTaggedWithParams func_80054058

/* Requests by sequence id */
#define SeqRequestStop func_8005265C
#define SeqStop func_8005276C
#define SeqStopWithRelease func_80052790
#define SeqRunStop func_800527B4
#define SeqRunStopWithRelease func_800527E8
#define SeqDoStop func_80052828
#define SeqRequestPause func_800535A0
#define SeqRunPause func_80053668
#define SeqDoPause func_800536A8
#define SeqRequestResume func_80053874
#define SeqRunResume func_8005392C
#define SeqDoResume func_8005395C

/* Requests for every sequence */
#define SeqRequestStopAll func_80052A28
#define SeqStopAll func_80052B18
#define SeqStopAllWithRelease func_80052B3C
#define SeqRunStopAll func_80052B60
#define SeqRunStopAllWithRelease func_80052B84
#define SeqDoStopAll func_80052BB4
#define SeqRequestPauseAll func_80053AC4
#define SeqRunPauseAll func_80053B7C
#define SeqDoPauseAll func_80053BBC
#define SeqRequestResumeAll func_80053DA4
#define SeqRunResumeAll func_80053E4C
#define SeqDoResumeAll func_80053E7C

/* Requests by tag */
#define SeqApplyParams func_800540AC
#define SeqUpdateTag func_80054310
#define SeqRunUpdateTag func_8005435C
#define SeqDoUpdateTag func_80054398
#define SeqGetTagState func_8005451C
#define SeqRequestStopTag func_80054608
#define SeqStopTag func_80054718
#define SeqStopTagWithRelease func_8005473C
#define SeqRunStopTag func_80054760
#define SeqRunStopTagWithRelease func_80054794
#define SeqDoStopTag func_800547D4

/* Queries */
#define SeqCountPlaying func_800549E0
#define SeqListPlaying func_80054A98
#define SeqCountTag func_80054B84
#define SeqListTags func_80054C3C

/* Master volumes and callbacks */
#define SeqAddCallback func_80052DA0
#define SeqRemoveCallback func_80052EA0
#define SeqGetEffectVolume func_80052FD0
#define SeqGetMusicVolume func_80053008
#define SeqSetEffectVolume func_80053040
#define SeqRunSetEffectVolume func_8005307C
#define SeqDoSetEffectVolume func_800530AC
#define SeqSetMusicVolume func_8005328C
#define SeqRunSetMusicVolume func_800532C8
#define SeqDoSetMusicVolume func_800532F8

/* Handles */
#define SeqGetInstance func_80054D30
#define SeqGetTrack func_80054D90
#define SeqOpenHandle func_80054E30
#define SeqGetHandleState func_80054E88
#define SeqCloseHandle func_80054EF8
#define SeqHandlePlayWithParams func_80055030
#define SeqHandlePlay func_80055148
#define SeqHandlePlayTrackWithParams func_80055168
#define SeqHandlePlayTrack func_800551F4
#define SeqHandleGetParams func_80055214
#define SeqHandleSetParams func_80055304
#define SeqHandleStop func_800553F4
#define SeqHandleSetTempo func_80055508
#define SeqHandleRewind func_80055660
#define SeqTrackAdvance func_800557A0
#define SeqTrackSeek func_800559D4
#define SeqHandleAdvance func_80055C08
#define SeqHandleSeek func_80055D68
#define SeqHandleGetTime func_80055EC0

/* Single-track controls */
#define SeqTrackResume func_80053500
#define SeqTrackPause func_80053550
#define SeqTrackSetProgram func_80055F90
#define SeqTrackSetPitchBend func_80055FF4
#define SeqTrackSetVolume func_80056058
#define SeqTrackSetPan func_800560B0
#define SeqSendControl func_80056108
#define SeqTrackSetParams func_8005614C
#define SeqTrackGetParams func_800563B8
#define SeqHandleSetProgram func_80056520
#define SeqHandleNoteOn func_8005654C
#define SeqRunTrackNoteOn func_800565B8
#define SeqDoTrackNoteOn func_80056618
#define SeqTrackNoteOff func_800566EC
#define SeqHandleNoteOff func_80056744
#define SeqHandleSetPitchBend func_80056770
#define SeqTrackOp0A func_800567A0
#define SeqHandleOp0A func_800567F8
#define SeqTrackOp0B func_80056824
#define SeqHandleOp0B func_8005687C
#define SeqHandleSetVolume func_800568A8
#define SeqHandleSetPan func_800568D4
#define SeqTrackSetSustain func_80056900
#define SeqHandleSetSustain func_80056958
#define SeqTrackSetReverb func_80056984
#define SeqHandleSetReverb func_800569DC
#define SeqTrackOp10 func_80056A08
#define SeqHandleOp10 func_80056A60
#define SeqRequestTrackControl func_80056A8C
#define SeqRunTrackControl func_80056AF8
#define SeqDoTrackControl func_80056B58

/* System layer: memory, errors and decompression hooks */
#define AudioSetErrorCallback func_80057140
#define AudioReportError func_8005714C
#define SeqSetDecompressor func_80057178
#define SeqDecompress func_80057184
#define SeqSystemInit func_800571CC     /* empty */
#define SeqSystemExit func_800571D4     /* empty */
#define SeqAlloc func_800571DC          /* always fails */
#define SeqFree func_800571E8           /* empty */
#define SeqDisableInterrupts func_8005C290
#define SeqRestoreInterrupts func_8005C2B0

/* ROM files */
#define RomFileOpen func_800573BC
#define RomFileRead func_800573D0
#define RomFileSeek func_80057424
#define RomFileTell func_80057460
#define RomFileClose func_8005746C      /* empty */

/* Debug strings: one '0' or '1' per slot */
#define SeqDebugInstances func_800574B0
#define SeqDebugTracks func_80057650
#define SeqDebugTrackVolume func_800577EC
#define SeqDebugVoices func_80057838
#define SeqDebugReleasing func_800579D4

/* Timing and locking */
#define SeqDisableUpdates func_800571F0
#define SeqEnableUpdates func_800571FC
#define SeqTick func_80057308
#define SeqTimerStart func_8005738C
#define SeqTimerStop func_800573A4
#define SeqLock func_8005720C
#define SeqUnlock func_8005724C
#define SeqGetFrameRate func_8005728C
#define SeqCalcTickRate func_80057294

/* Command queue */
#define SeqCopyBytes func_80057B70
#define SeqQueueCommand func_80057BA0
#define SeqQueueArgs func_80057BF8
#define SeqReadArgs func_80057CA4
#define SeqRunCommands func_80057CE8

/* Track data and per-frame update */
#define SeqReadVarLen func_80057E30
#define SeqWriteVarLen func_80057E84
#define SeqVarLenSize func_80057EF4
#define SeqUpdateTracks func_8005925C

/* Driver 0: keeps track state but makes no sound */
#define SeqNullInit func_80057F74
#define SeqNullExit func_80057FAC
#define SeqNullUpdate func_80057FB4
#define SeqNullStop func_80057FCC
#define SeqNullSilence func_80058148
#define SeqNullProgram func_80058150
#define SeqNullOp08 func_80058178
#define SeqNullPitchBend func_80058180
#define SeqNullOp0A func_800581A4
#define SeqNullOp0B func_800581AC
#define SeqNullVolume func_800581B4
#define SeqNullPan func_800581D0
#define SeqNullSustain func_800581EC
#define SeqNullReverb func_800581F4
#define SeqNullOp10 func_800581FC
#define SeqNullNoteOn func_80058204
#define SeqNullNoteOff func_8005820C

/* gSeqControlOps, in opcode order */
#define SeqOpCallback func_80058214
#define SeqOpGateJump func_80058338
#define SeqOpCounterJump func_80058418
#define SeqOpResetGates func_80058504
#define SeqOpResetCounters func_800585D0
#define SeqOpSetCounter func_8005869C
#define SeqOpSeqTempo func_800586DC
#define SeqOpSeqCall func_80058878
#define SeqOpSeqJump func_80058A30
#define SeqOpSeqReturn func_80058BC0
#define SeqOpSeqEnd func_80058CF8
#define SeqOpTrackTempo func_80058F88
#define SeqOpTrackCall func_80058FEC
#define SeqOpTrackJump func_80059074
#define SeqOpTrackReturn func_800590E0
#define SeqOpTrackEnd func_8005913C
#define SeqOpNop func_80059254

/* Synth driver (offroad_synth.h): release time, in milliseconds, used when
   voices are stopped, and the voices SeqDoPauseAll saves for SeqDoResumeAll */
#define SynthBeginSave func_80059644
#define SynthEndSave func_80059674
#define SynthRestoreVoices func_80059680
#define SynthSetRelease func_80059894
#define SynthGetRelease func_800598A0

extern void SeqReportError(s32 error);
extern SeqPlayer *SeqGetPlayer(void);
extern s32 SeqIsInitialized(void);
extern s32 SeqIsOpen(void);
extern s32 SeqIsLoaded(s32 seqId);
extern void SeqLock(void);
extern void SeqUnlock(void);
extern s16 SeqGetFrameRate(void);
extern s32 SeqCalcTickRate(s16 frameRate, s16 ticksPerBeat, s16 tempo);
extern void SeqQueueCommand(s32 cmd);
extern void SeqQueueArgs(void *data, s32 len);
extern void SeqReadArgs(void *dst, s32 len);
extern s32 SeqDecompress(u8 compression, s32 file, s32 offset, void *dst, s32 size);
extern void SeqDisableUpdates(void);
extern void SeqEnableUpdates(void);
extern RomFile *RomFileOpen(s32 rom);
extern s32 RomFileRead(void *dst, s32 len, RomFile *file);
extern s32 RomFileSeek(RomFile *file, s32 offset, s32 whence);
extern void RomFileClose(RomFile *file);
extern s32 SeqGetNumSequences(void);
extern void SeqLoadReportError(s32 error);
extern s32 SeqIsValidId(s32 seqId);
extern s32 SeqFileOpen(void);
extern void SeqFileClose(void);
extern s32 SeqGetLoadSize(s32 seqId);
extern s32 SeqLoad(s32 seqId, u8 *dst);
extern void SeqStop(s32 seqId);
extern void SeqStopAll(void);
extern void SeqPlayTaggedWithParams(s32 seqId, s32 tag, SeqTrackParams *params);
extern void SeqUpdateTag(s32 tag, SeqTrackParams *params);
extern s32 SeqGetTagState(s32 tag);
extern void SeqStopTag(s32 tag);
extern void SeqSetEffectVolume(s8 volume);
extern void SeqSetMusicVolume(s8 volume);
extern void SynthBeginSave(s32 flags);
extern void SynthEndSave(void);
extern void SynthRestoreVoices(s16 seqId, u8 trackId, SeqTrack *track);
extern void SynthSetRelease(s32 release);
extern s32 SynthGetRelease(void);
extern void SeqClearMemory(s32 dst, s32 len);
extern s32 SeqInit(void);
extern void SeqInitTrack(SeqTrack *track, SeqTrackData *data, SeqTrackParams *params);
extern s32 SeqStart(SeqEntry *entry, s32 seqId, s32 tag, s32 hold, SeqTrackParams *params);
extern void SeqApplyParams(SeqTrack *track, SeqTrackParams *params);
extern void SeqDoUpdateTag(s32 tag, SeqTrackParams *params);
extern void SeqTrackSetParams(SeqTrack *track, SeqTrackParams *params);
extern void SeqTrackGetParams(SeqTrack *track, SeqTrackParams *params);
extern void AudioReportError(char *message, s32 arg1, s32 arg2);
extern s32 SeqAlloc(s32 size);
extern void SeqCopyBytes(u8 *dst, u8 *src, s32 len);
extern u8 *SeqReadVarLen(u8 *src, s32 *out);
extern s32 SeqUnload(s32 seqId);

#endif
