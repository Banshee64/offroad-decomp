#ifndef OFFROAD_LIBAUDIO_H
#define OFFROAD_LIBAUDIO_H

/*
 * SDK libaudio records (synthesizer driver 0x8005C2D0-0x8005D190 and the
 * filter chain 0x80062DD0-0x80066070). Type and field names are the SDK's
 * (libaudio.h, synthInternals.h, abi.h); every layout below was checked
 * against the offsets this ROM's code uses.
 *
 * Built by both compilers: KMC GCC for the SDK objects and IDO 5.3 for the
 * game's audio driver (through offroad_audio.h), so no f32 typedef here
 * (offroad_sequencer.h owns it). The libaudio prototypes are at the end;
 * alHeapDBAlloc and the alSyn voice calls are in offroad_audio.h.
 */
#include "offroad_types.h"

/* ---- Audio command list (abi.h) ---- */

/* The command and state types are the SDK abi.h's (same layouts). This
 * header takes abi.h's guard, so a file that also includes <PR/mbi.h> gets
 * one copy: abi.h's if it came first, these otherwise. */
#ifndef _ABI_H_
#define _ABI_H_
#define OFFROAD_ABI_TYPES

typedef struct {
    /* 0x00 */ unsigned int w0;
    /* 0x04 */ unsigned int w1;
} Awords;

typedef union {
    Awords words;
    long long force_union_align;
} Acmd; /* 0x08 */

#endif /* _ABI_H_ */

/* Opcodes */
#define A_SPNOOP 0
#define A_ADPCM 1
#define A_CLEARBUFF 2
#define A_ENVMIXER 3
#define A_LOADBUFF 4
#define A_RESAMPLE 5
#define A_SAVEBUFF 6
#define A_SEGMENT 7
#define A_SETBUFF 8
#define A_SETVOL 9
#define A_DMEMMOVE 10
#define A_LOADADPCM 11
#define A_MIXER 12
#define A_INTERLEAVE 13
#define A_POLEF 14
#define A_SETLOOP 15

/* Command flags */
#define A_INIT 0x01
#define A_CONTINUE 0x00
#define A_LOOP 0x02
#define A_OUT 0x02
#define A_LEFT 0x02
#define A_RIGHT 0x00
#define A_VOL 0x04
#define A_RATE 0x00
#define A_AUX 0x08
#define A_NOAUX 0x00
#define A_MAIN 0x00
#define A_MIX 0x10

/* Audio command packing: bits [s, s+w) of a command word hold field v. */
#define ACMD_FIELD(v, s, w) \
    ((unsigned int)(((unsigned int)(v) & ((0x01 << (w)) - 1)) << (s)))
#define ACMD_PUT(pkt, hi, lo) { \
    Acmd *_a = (Acmd *)(pkt); \
    _a->words.w0 = (hi); \
    _a->words.w1 = (lo); \
}

#define aADPCMdec(pkt, f, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_ADPCM, 24, 8) | ACMD_FIELD(f, 16, 8), \
             (unsigned int)(s))
#define aClearBuffer(pkt, d, c) \
    ACMD_PUT(pkt, ACMD_FIELD(A_CLEARBUFF, 24, 8) | ACMD_FIELD(d, 0, 24), \
             (unsigned int)(c))
#define aEnvMixer(pkt, f, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_ENVMIXER, 24, 8) | ACMD_FIELD(f, 16, 8), \
             (unsigned int)(s))
#define aInterleave(pkt, l, r) \
    ACMD_PUT(pkt, ACMD_FIELD(A_INTERLEAVE, 24, 8), \
             ACMD_FIELD(l, 16, 16) | ACMD_FIELD(r, 0, 16))
#define aLoadBuffer(pkt, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_LOADBUFF, 24, 8), \
             (unsigned int)(s))
#define aMix(pkt, f, g, i, o) \
    ACMD_PUT(pkt, ACMD_FIELD(A_MIXER, 24, 8) | ACMD_FIELD(f, 16, 8) | ACMD_FIELD(g, 0, 16), \
             ACMD_FIELD(i, 16, 16) | ACMD_FIELD(o, 0, 16))
#define aResample(pkt, f, p, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_RESAMPLE, 24, 8) | ACMD_FIELD(f, 16, 8) | ACMD_FIELD(p, 0, 16), \
             (unsigned int)(s))
#define aSaveBuffer(pkt, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_SAVEBUFF, 24, 8), \
             (unsigned int)(s))
#define aSetBuffer(pkt, f, i, o, c) \
    ACMD_PUT(pkt, ACMD_FIELD(A_SETBUFF, 24, 8) | ACMD_FIELD(f, 16, 8) | ACMD_FIELD(i, 0, 16), \
             ACMD_FIELD(o, 16, 16) | ACMD_FIELD(c, 0, 16))
#define aSetVolume(pkt, f, v, t, r) \
    ACMD_PUT(pkt, ACMD_FIELD(A_SETVOL, 24, 8) | ACMD_FIELD(f, 16, 16) | ACMD_FIELD(v, 0, 16), \
             ACMD_FIELD(t, 16, 16) | ACMD_FIELD(r, 0, 16))
#define aSegment(pkt, s, b) \
    ACMD_PUT(pkt, ACMD_FIELD(A_SEGMENT, 24, 8), \
             ACMD_FIELD(s, 24, 8) | ACMD_FIELD(b, 0, 24))
#define aSetLoop(pkt, a) \
    ACMD_PUT(pkt, ACMD_FIELD(A_SETLOOP, 24, 8), \
             (unsigned int)(a))
#define aDMEMMove(pkt, i, o, c) \
    ACMD_PUT(pkt, ACMD_FIELD(A_DMEMMOVE, 24, 8) | ACMD_FIELD(i, 0, 24), \
             ACMD_FIELD(o, 16, 16) | ACMD_FIELD(c, 0, 16))
#define aLoadADPCM(pkt, c, d) \
    ACMD_PUT(pkt, ACMD_FIELD(A_LOADADPCM, 24, 8) | ACMD_FIELD(c, 0, 24), \
             (unsigned int)(d))
#define aPoleFilter(pkt, f, g, s) \
    ACMD_PUT(pkt, ACMD_FIELD(A_POLEF, 24, 8) | ACMD_FIELD(f, 16, 8) | ACMD_FIELD(g, 0, 16), \
             (unsigned int)(s))

/* DMEM buffer offsets (synthInternals.h) */
#define AL_DECODER_IN 0
#define AL_RESAMPLER_OUT 0
#define AL_TEMP_0 0
#define AL_DECODER_OUT 320
#define AL_TEMP_1 320
#define AL_TEMP_2 640
#define AL_MAIN_L_OUT 1088
#define AL_MAIN_R_OUT 1408
#define AL_AUX_L_OUT 1728
#define AL_AUX_R_OUT 2048

/* ---- Lists, heap, players ---- */

typedef struct ALLink_s {
    /* 0x00 */ struct ALLink_s *next;
    /* 0x04 */ struct ALLink_s *prev;
} ALLink; /* 0x08 */

typedef struct {
    /* 0x00 */ u8 *base;
    /* 0x04 */ u8 *cur;
    /* 0x08 */ s32 len;
    /* 0x0C */ s32 count;
} ALHeap; /* 0x10 */

typedef s32 ALMicroTime;
typedef ALMicroTime (*ALVoiceHandler)(void *);

typedef struct ALPlayer_s {
    /* 0x00 */ struct ALPlayer_s *next;
    /* 0x04 */ void *clientData;
    /* 0x08 */ ALVoiceHandler handler;
    /* 0x0C */ ALMicroTime callTime;
    /* 0x10 */ s32 samplesLeft;
} ALPlayer; /* 0x14 */

/* ---- Wave tables ---- */

#ifdef OFFROAD_ABI_TYPES /* else from abi.h */
typedef short ADPCM_STATE[16];
typedef short POLEF_STATE[4];
typedef short RESAMPLE_STATE[16];
typedef short ENVMIX_STATE[40];
#endif

typedef struct {
    /* 0x00 */ u32 start;
    /* 0x04 */ u32 end;
    /* 0x08 */ u32 count;
    /* 0x0C */ ADPCM_STATE state;
} ALADPCMloop; /* 0x2C */

typedef struct {
    /* 0x00 */ s32 order;
    /* 0x04 */ s32 npredictors;
    /* 0x08 */ s16 book[1];
} ALADPCMBook;

typedef struct {
    /* 0x00 */ u32 start;
    /* 0x04 */ u32 end;
    /* 0x08 */ u32 count;
} ALRawLoop; /* 0x0C */

typedef struct {
    /* 0x00 */ ALADPCMloop *loop;
    /* 0x04 */ ALADPCMBook *book;
} ALADPCMWaveInfo;

typedef struct {
    /* 0x00 */ ALRawLoop *loop;
} ALRAWWaveInfo;

#define AL_ADPCM_WAVE 0
#define AL_RAW16_WAVE 1

typedef struct ALWaveTable_s {
    /* 0x00 */ u8 *base;
    /* 0x04 */ s32 len;
    /* 0x08 */ u8 type;
    /* 0x09 */ u8 flags;
    /* 0x0C */ union {
        ALADPCMWaveInfo adpcmWave;
        ALRAWWaveInfo rawWave;
    } waveInfo;
} ALWaveTable; /* 0x14 */

/* The DMA callback an ALDMANew hands out: returns the RDRAM address of len
 * bytes of sample data at ROM address addr. */
typedef s32 (*ALDMAproc)(s32 romAddr, s32 length, void *dmaState); /* returns the RAM address of the data */
typedef s32 (*(*ALDMANew)(void *state))(s32 addr, s32 len, void *dmaState);

/* ---- Parameter updates ---- */

/* ALFilter setParam ids (paramID) */
enum {
    AL_FILTER_FREE_VOICE,       /* 0 */
    AL_FILTER_SET_SOURCE,       /* 1 */
    AL_FILTER_ADD_SOURCE,       /* 2 */
    AL_FILTER_ADD_UPDATE,       /* 3 */
    AL_FILTER_RESET,            /* 4 */
    AL_FILTER_SET_WAVETABLE,    /* 5 */
    AL_FILTER_SET_DRAM,         /* 6 */
    AL_FILTER_SET_PITCH,        /* 7 */
    AL_FILTER_SET_UNITY_PITCH,  /* 8 */
    AL_FILTER_START,            /* 9 */
    AL_FILTER_SET_STATE,        /* 10 */
    AL_FILTER_SET_VOLUME,       /* 11 */
    AL_FILTER_SET_PAN,          /* 12 */
    AL_FILTER_START_VOICE_ALT,  /* 13 */
    AL_FILTER_START_VOICE,      /* 14 */
    AL_FILTER_STOP_VOICE,       /* 15 */
    AL_FILTER_SET_FXAMT         /* 16 */
};

typedef struct ALParam_s {
    /* 0x00 */ struct ALParam_s *next;
    /* 0x04 */ s32 delta;
    /* 0x08 */ s16 type;
    /* 0x0C */ union {
        float f;
        s32 i;
    } data;
    /* 0x10 */ union {
        float f;
        s32 i;
    } moredata;
    /* 0x14 */ union {
        float f;
        s32 i;
    } stillmoredata;
    /* 0x18 */ union {
        float f;
        s32 i;
    } yetstillmoredata;
} ALParam; /* 0x1C */

/* AL_FILTER_START_VOICE_ALT update */
typedef struct {
    /* 0x00 */ struct ALParam_s *next;
    /* 0x04 */ s32 delta;
    /* 0x08 */ s16 type;
    /* 0x0A */ s16 unity; /* disable the resampler */
    /* 0x0C */ float pitch;
    /* 0x10 */ s16 volume;
    /* 0x12 */ u8 pan;
    /* 0x13 */ u8 fxMix;
    /* 0x14 */ s32 samples;
    /* 0x18 */ struct ALWaveTable_s *wave;
} ALStartParamAlt; /* 0x1C */

/* AL_FILTER_START_VOICE update */
typedef struct {
    /* 0x00 */ struct ALParam_s *next;
    /* 0x04 */ s32 delta;
    /* 0x08 */ s16 type;
    /* 0x0A */ s16 unity;
    /* 0x0C */ struct ALWaveTable_s *wave;
} ALStartParam;

/* AL_FILTER_FREE_VOICE update */
typedef struct {
    /* 0x00 */ struct ALParam_s *next;
    /* 0x04 */ s32 delta;
    /* 0x08 */ s16 type;
    /* 0x0C */ struct PVoice_s *pvoice;
} ALFreeParam;

/* ---- Filters ---- */

/* ALFilter.type */
enum {
    AL_ADPCM,   /* 0 */
    AL_RESAMPLE,/* 1 */
    AL_BUFFER,  /* 2 */
    AL_SAVE,    /* 3 */
    AL_ENVMIX,  /* 4 */
    AL_FX,      /* 5 */
    AL_AUXBUS,  /* 6 */
    AL_MAINBUS  /* 7 */
};

typedef Acmd *(*ALCmdHandler)(void *, s16 *, s32, s32, Acmd *);
typedef s32 (*ALSetParam)(void *, s32, void *);

typedef struct ALFilter_s {
    /* 0x00 */ struct ALFilter_s *source;
    /* 0x04 */ ALCmdHandler handler;
    /* 0x08 */ ALSetParam setParam;
    /* 0x0C */ s16 inp;
    /* 0x0E */ s16 outp;
    /* 0x10 */ s32 type;
} ALFilter; /* 0x14 */

/* Sample loader (load.c): ADPCM or raw 16-bit, picked by the wave type. */
typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ ADPCM_STATE *state;
    /* 0x18 */ ADPCM_STATE *lstate;
    /* 0x1C */ ALRawLoop loop;
    /* 0x28 */ struct ALWaveTable_s *table;
    /* 0x2C */ s32 bookSize;
    /* 0x30 */ s32 (*dma)(s32 addr, s32 len, void *state); /* ALDMAproc */
    /* 0x34 */ void *dmaState;
    /* 0x38 */ s32 sample;
    /* 0x3C */ s32 lastsam;
    /* 0x40 */ s32 first;
    /* 0x44 */ s32 memin;
} ALLoadFilter; /* 0x48 */

typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ RESAMPLE_STATE *state;
    /* 0x18 */ float ratio;
    /* 0x1C */ s32 upitch;
    /* 0x20 */ float delta;
    /* 0x24 */ s32 first;
    /* 0x28 */ ALParam *ctrlList;
    /* 0x2C */ ALParam *ctrlTail;
    /* 0x30 */ s32 motion;
} ALResampler; /* 0x34 */

typedef struct {
    /* 0x00 */ s16 fc;
    /* 0x02 */ s16 fgain;
    /* 0x08 */ union {
        s16 fccoef[16];
        long long force_aligned;
    } fcvec;
    /* 0x28 */ POLEF_STATE *fstate;
    /* 0x2C */ s32 first;
} ALLowPass; /* 0x30 */

typedef struct {
    /* 0x00 */ u32 input;
    /* 0x04 */ u32 output;
    /* 0x08 */ s16 ffcoef;
    /* 0x0A */ s16 fbcoef;
    /* 0x0C */ s16 gain;
    /* 0x10 */ float rsinc;
    /* 0x14 */ float rsval;
    /* 0x18 */ s32 rsdelta;
    /* 0x1C */ float rsgain;
    /* 0x20 */ ALLowPass *lp;
    /* 0x24 */ ALResampler *rs;
} ALDelay; /* 0x28 */

/* Reverb/effect (reverb.c) */
typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ s16 *base;
    /* 0x18 */ s16 *input;
    /* 0x1C */ u32 length;
    /* 0x20 */ ALDelay *delay;
    /* 0x24 */ u8 section_count;
    /* 0x28 */ ALSetParam paramHdl;
} ALFx; /* 0x2C */

typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ ENVMIX_STATE *state;
    /* 0x18 */ s16 pan;
    /* 0x1A */ s16 volume;
    /* 0x1C */ s16 cvolL;
    /* 0x1E */ s16 cvolR;
    /* 0x20 */ s16 dryamt;
    /* 0x22 */ s16 wetamt;
    /* 0x24 */ u16 lratl;
    /* 0x26 */ s16 lratm;
    /* 0x28 */ s16 ltgt;
    /* 0x2A */ u16 rratl;
    /* 0x2C */ s16 rratm;
    /* 0x2E */ s16 rtgt;
    /* 0x30 */ s32 delta;
    /* 0x34 */ s32 segEnd;
    /* 0x38 */ s32 first;
    /* 0x3C */ ALParam *ctrlList;
    /* 0x40 */ ALParam *ctrlTail;
    /* 0x44 */ ALFilter **sources;
    /* 0x48 */ s32 motion;
} ALEnvMixer; /* 0x4C */

/* alSynNew allocates 0x4C bytes for the one aux bus: room for one effect. */
typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ s32 sourceCount;
    /* 0x18 */ s32 maxSources;
    /* 0x1C */ ALFilter **sources;
    /* 0x20 */ ALFx fx[1];
} ALAuxBus; /* 0x4C */

typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ s32 sourceCount;
    /* 0x18 */ s32 maxSources;
    /* 0x1C */ ALFilter **sources;
} ALMainBus; /* 0x20 */

typedef struct {
    /* 0x00 */ ALFilter filter;
    /* 0x14 */ s32 dramout;
    /* 0x18 */ s32 first;
} ALSave; /* 0x1C */

/* ---- Voices and the synthesizer ---- */

/* Physical voice: one loader -> resampler -> envelope mixer chain. */
typedef struct PVoice_s {
    /* 0x00 */ ALLink node;
    /* 0x08 */ struct ALVoice_s *vvoice;
    /* 0x0C */ ALFilter *channelKnob; /* the envmixer */
    /* 0x10 */ ALLoadFilter decoder;
    /* 0x58 */ ALResampler resampler;
    /* 0x8C */ ALEnvMixer envmixer;
    /* 0xD8 */ s32 offset; /* samples until a stolen voice is free */
} PVoice; /* 0xDC */

typedef struct ALVoice_s {
    /* 0x00 */ ALLink node;
    /* 0x08 */ struct PVoice_s *pvoice;
    /* 0x0C */ struct ALWaveTable_s *table;
    /* 0x10 */ void *clientPrivate;
    /* 0x14 */ s16 state;
    /* 0x16 */ s16 priority;
    /* 0x18 */ s16 fxBus;
    /* 0x1A */ s16 unityPitch;
} ALVoice; /* 0x1C */

typedef struct {
    /* 0x00 */ s16 priority;
    /* 0x02 */ s16 fxBus;
    /* 0x04 */ u8 unityPitch;
} ALVoiceConfig;

#define AL_FX_NONE 0
#define AL_FX_SMALLROOM 1
#define AL_FX_BIGROOM 2
#define AL_FX_CHORUS 3
#define AL_FX_FLANGE 4
#define AL_FX_ECHO 5
#define AL_FX_CUSTOM 6

typedef struct {
    /* 0x00 */ s32 maxVVoices;
    /* 0x04 */ s32 maxPVoices;
    /* 0x08 */ s32 maxUpdates;
    /* 0x0C */ s32 maxFXbusses;
    /* 0x10 */ void *dmaproc; /* ALDMANew */
    /* 0x14 */ ALHeap *heap;
    /* 0x18 */ s32 outputRate;
    /* 0x1C */ u8 fxType;
    /* 0x20 */ s32 *params;
} ALSynConfig; /* 0x24 */

typedef struct {
    /* 0x00 */ ALPlayer *head;
    /* 0x04 */ ALLink pFreeList;
    /* 0x0C */ ALLink pAllocList;
    /* 0x14 */ ALLink pLameList;
    /* 0x1C */ s32 paramSamples;
    /* 0x20 */ s32 curSamples;
    /* 0x24 */ ALDMANew dma;
    /* 0x28 */ ALHeap *heap;
    /* 0x2C */ ALParam *paramList;
    /* 0x30 */ ALMainBus *mainBus;
    /* 0x34 */ ALAuxBus *auxBus;
    /* 0x38 */ ALFilter *outputFilter;
    /* 0x3C */ s32 numPVoices;
    /* 0x40 */ s32 maxAuxBusses;
    /* 0x44 */ s32 outputRate;
    /* 0x48 */ s32 maxOutSamples;
} ALSynth; /* 0x4C */

typedef struct {
    /* 0x00 */ ALSynth drvr;
} ALGlobals;

extern ALGlobals *alGlobals; /* 0x80084D00 */

/* Synthesizer driver. */
extern void alSynNew(ALSynth *drvr, ALSynConfig *config);
extern void alSynDelete(ALSynth *drvr);
extern ALParam *__allocParam(void);
extern ALFx *alSynAllocFX(ALSynth *drvr, s16 bus, ALSynConfig *config, ALHeap *heap);

/* Filters: constructors, command-list pulls (ALCmdHandler) and parameter
 * setters (ALSetParam). alLoadParam returns nothing in this ROM. */
extern void alFilterNew(ALFilter *f, ALCmdHandler handler, ALSetParam setParam, s32 type);
extern void alLoadNew(ALLoadFilter *f, ALDMANew dmaNew, ALHeap *heap);
extern void alResampleNew(ALResampler *r, ALHeap *heap);
extern void alEnvmixerNew(ALEnvMixer *e, ALHeap *heap);
extern Acmd *alAdpcmPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern Acmd *alResamplePull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern Acmd *alEnvmixerPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern Acmd *alAuxBusPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern Acmd *alMainBusPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern Acmd *alSavePull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);
extern void alLoadParam(void *filter, s32 paramID, void *param);
extern s32 alResampleParam(void *filter, s32 paramID, void *param);
extern s32 alEnvmixerParam(void *filter, s32 paramID, void *param);
extern s32 alAuxBusParam(void *filter, s32 paramID, void *param);
extern s32 alMainBusParam(void *filter, s32 paramID, void *param);
extern s32 alSaveParam(void *filter, s32 paramID, void *param);
extern s32 alFxParam(void *filter, s32 paramID, void *param);

#endif
