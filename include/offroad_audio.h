#ifndef OFFROAD_AUDIO_H
#define OFFROAD_AUDIO_H

/*
 * Audio manager (0x800501A0-0x80051030): starts the SDK synthesizer, builds
 * one audio task per video frame and streams samples from ROM through a pool
 * of DMA buffers. It follows the SDK's example audio manager.
 *
 * The sequencer runs as a synthesizer player that is called every 8,333
 * microseconds (120 times a second).
 */
#include "offroad_sequencer.h"

typedef long long Acmd;

typedef struct ALLink {
    /* 0x00 */ struct ALLink *next;
    /* 0x04 */ struct ALLink *prev;
} ALLink;

typedef struct {
    /* 0x00 */ u8 unk0[0x1C];
} ALVoice;

typedef struct {
    /* 0x00 */ s16 priority;
    /* 0x02 */ s16 fxBus;
    /* 0x04 */ u8 unityPitch;
} ALVoiceConfig;

typedef struct ALPlayer {
    /* 0x00 */ struct ALPlayer *next;
    /* 0x04 */ void *clientData;
    /* 0x08 */ s32 (*handler)(void *);
    /* 0x0C */ s32 callTime;
    /* 0x10 */ s32 samplesLeft;
} ALPlayer;

#define AL_FX_CUSTOM 6

typedef struct {
    /* 0x00 */ s32 maxVVoices;
    /* 0x04 */ s32 maxPVoices;
    /* 0x08 */ s32 maxUpdates;
    /* 0x0C */ s32 maxFXbusses;
    /* 0x10 */ void *dmaproc;
    /* 0x14 */ void *heap;
    /* 0x18 */ s32 outputRate;
    /* 0x1C */ u8 fxType;
    /* 0x20 */ s32 *params;
} ALSynConfig;

/* Settings passed to AudioInit. */
typedef struct {
    /* 0x00 */ f32 framesPerSecond;
    /* 0x04 */ u32 outputRate;
    /* 0x08 */ s32 maxCmds; /* per command list */
    /* 0x0C */ void *heap;
    /* 0x10 */ s32 waveRom; /* sample data */
    /* 0x14 */ s32 fxType;
    /* 0x18 */ s32 *fxParams; /* only for AL_FX_CUSTOM */
} AudioConfig;

/* Cached piece of sample data. */
typedef struct {
    /* 0x00 */ ALLink node;
    /* 0x08 */ u32 startAddr;
    /* 0x0C */ u32 lastFrame;
    /* 0x10 */ char *ptr;
} AudioDmaBuffer; /* 0x14 */

typedef struct {
    /* 0x00 */ u8 initialized;
    /* 0x04 */ AudioDmaBuffer *firstUsed;
    /* 0x08 */ AudioDmaBuffer *firstFree;
} AudioDmaState;

/* An output buffer and the RSP task that fills it. */
typedef struct {
    /* 0x00 */ s16 *data;
    /* 0x04 */ s16 frameSamples;
    /* 0x08 */ OffroadOSTask task;
} AudioOutput; /* 0x48 */

#define AUDIO_NUM_OUTPUTS 3

typedef struct {
    /* 0x00 */ Acmd *cmdLists[2];
    /* 0x08 */ AudioOutput *outputs[AUDIO_NUM_OUTPUTS];
    /* 0x14 */ u8 globals[0x4C]; /* ALGlobals */
} AudioManager;

typedef struct {
    /* 0x00 */ u8 unk0[0x18];
} AudioIoMesg;

extern u32 D_80084A50;
extern u32 D_80084A54;
extern u32 D_80084A58;
extern s32 D_80084A5C;
extern AudioOutput *D_80084A60;
extern s32 D_80084A64;
extern void *D_80084D00;
extern AudioManager D_8008B510;
extern AudioDmaState D_8008B570;
extern AudioDmaBuffer *D_8008B57C;
extern u32 D_8008B580;
extern u32 D_8008B584;
extern u32 D_8008B588;
extern u32 D_8008B58C;
extern ALVoice *D_8008B590;
extern s32 D_8008B598[];
extern AudioIoMesg *D_8008B5B0;
extern void **D_8008B5B4;
extern s32 D_8008B5B8[];
extern void *D_8008B5D0[];

#define gAudioFrame D_80084A50
#define gAudioNumDmas D_80084A54        /* started this frame */
#define gAudioCmdListIndex D_80084A58
#define gAudioOutputIndex D_80084A5C
#define gAudioLastOutput D_80084A60
#define gAudioReady D_80084A64
#define gAudioSynth D_80084D00          /* alGlobals */
#define gAudioManager D_8008B510
#define gAudioDmaState D_8008B570
#define gAudioDmaBuffers D_8008B57C
#define gAudioMinSamples D_8008B580     /* per frame */
#define gAudioFrameSamples D_8008B584
#define gAudioMaxSamples D_8008B588
#define gAudioMaxCmds D_8008B58C
#define gAudioVoices D_8008B590         /* [SynthVoice.index] */
#define gAudioDmaQueue D_8008B598
#define gAudioDmaMesgs D_8008B5B0
#define gAudioDmaMesgBuf D_8008B5B4
#define gAudioReadQueue D_8008B5B8      /* for AudioReadRom */
#define gAudioReadMesgBuf D_8008B5D0

#define AudioFillBytes func_800501A0
#define AudioReadRom func_800501D4
#define AudioMsToSamples func_80050270
#define AudioInit func_800502BC
#define AudioCreateManager func_800504B0
#define AudioNextTask func_800509CC
#define AudioBuildTask func_80050A78
#define AudioDma func_80050C28
#define AudioDmaNew func_80050DFC
#define AudioClearDma func_80050E30
#define AudioClose func_80050F80
#define AudioAddSeqPlayer func_80050FB0
#define AudioSeqPlayerHandler func_80051004

/* SDK functions */
#define alInit func_8005C2D0
#define alClose func_8005C2FC
#define alLink func_8005C32C
#define alUnlink func_8005C34C
#define alHeapInit func_8005C380
#define alHeapDBAlloc func_8005C3C0
#define alAudioFrame func_8005C6DC
#define alSynAddPlayer func_8005CAB0
#define alSynFreeVoice func_8005CB00
#define alSynAllocVoice func_8005CBA0
#define alSynStopVoice func_8005CD80
#define alSynStartVoiceParams func_8005CE00
#define alSynSetPitch func_8005CF00
#define alSynSetVol func_8005CF90
#define alSynSetPan func_8005D050
#define alSynSetPriority func_8005D0E0
#define osAiGetLength func_8005D6A0
#define osAiSetFrequency func_8005D6B0
#define osAiSetNextBuffer func_8005D7E0
#define osPiStartDma func_800613C0
#define osInvalDCache func_80061BD0
#define osCreateMesgQueue func_80061EF0
#define osRecvMesg func_800623F0
#define osVirtualToPhysical func_80062D10

extern void alSynFreeVoice(void *synth, ALVoice *voice);
extern void alSynAllocVoice(void *synth, ALVoice *voice, ALVoiceConfig *config);
extern void alSynStopVoice(void *synth, ALVoice *voice);
extern void alSynSetPitch(void *synth, ALVoice *voice, f32 pitch);
extern void alSynSetVol(void *synth, ALVoice *voice, s16 volume, s32 usec);
extern void alSynSetPan(void *synth, ALVoice *voice, u8 pan);
extern void alSynSetPriority(void *synth, ALVoice *voice, s16 priority);

#endif
