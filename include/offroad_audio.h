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

#include "offroad_libaudio.h" /* Acmd, ALLink, ALVoice, ALPlayer, ALSynConfig ... */
#include "offroad_os.h" /* OSMesgQueue, OSIoMesg and the libultra prototypes */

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
extern OSMesgQueue D_8008B598;
extern OSIoMesg *D_8008B5B0;
extern OSMesg *D_8008B5B4;
extern OSMesgQueue D_8008B5B8;
extern OSMesg D_8008B5D0[];

/* ROM addresses of the sound data that GameMain hands to the sequencer
 * and the synthesizer. */
#define gRomSeqFile D_00C75030 /* SN64 sequence file: SeqGetMemorySize, SeqOpen */
#define gRomSeqTable D_00C84340 /* SSEQ table: SeqGetTableSize, SeqLoadTable */
#define gRomWaveData D_00C871C0 /* sample data: AudioConfig.waveRom */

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

extern void AudioFillBytes(u8 *dst, u8 value, s32 len);
extern s32 AudioReadRom(u32 romAddr, void *dst, s32 size);
extern OffroadOSTask *AudioBuildTask(AudioOutput *output);
extern ALDMAproc AudioDmaNew(void); /* takes no state argument, unlike ALDMANew */

extern void *alHeapDBAlloc(u8 *file, s32 line, ALHeap *heap, s32 count, s32 size);
extern ALHeap gAudioHeap; /* the game's audio heap (AudioStartup) */
extern void alSynFreeVoice(ALSynth *synth, ALVoice *voice);
extern s32 alSynAllocVoice(ALSynth *synth, ALVoice *voice, ALVoiceConfig *config);
extern void alSynStopVoice(ALSynth *synth, ALVoice *voice);
extern void alSynSetPitch(ALSynth *synth, ALVoice *voice, f32 pitch);
extern void alSynSetVol(ALSynth *synth, ALVoice *voice, s16 volume, s32 usec);
/* alSynSetPan takes pan as an int and masks it to 8 bits itself (8005D050). */
extern void alSynSetPan(ALSynth *synth, ALVoice *voice, s32 pan);
extern void alSynSetPriority(ALSynth *synth, ALVoice *voice, s16 priority);

#endif
