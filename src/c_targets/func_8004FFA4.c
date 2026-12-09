/* kmc-flags: -g */
#include "offroad_audio.h"
#include "offroad_sound.h"

extern u8 gAudioHeap[];  /* audio heap (ALHeap) */
extern u8 gAudioHeapMem[];  /* its memory */
extern u8 D_00C75030[], D_00C84340[], D_00C871C0[]; /* ROM: SN64, SSEQ, samples */
extern s32 D_80000300;   /* osTvType; 0 is PAL */
extern void AudioErrorStub(void); /* empty */
extern void alHeapInit(void *heap, void *base, u32 len);
extern void *alHeapDBAlloc(void *file, s32 line, void *heap, s32 num, u32 size);
extern void AudioSetErrorCallback(void (*callback)(void));
extern void AudioInit(AudioConfig *config);
extern u32 SeqGetMemorySize(u32 rom);
extern void SeqOpen(u32 rom, void *memory, u32 len);
extern u32 SeqGetTableSize(SeqPlayer *player, u32 rom);
/* The callee takes four arguments; retail passes the size as a fifth. */
extern void SeqLoadTable(SeqPlayer *player, u32 rom, s32 keepOpen, void *table, u32 size);
extern void func_80050128(void);

/* Start the audio system: set up the heap and audio manager, then load the
   instruments, the sequence table and every sequence. */
void AudioStartup(void)
{
    AudioConfig config;
    SeqConfig unused; /* gives retail's stack frame; the limits stay at their defaults */
    u32 size;
    u32 tableSize;
    void *data;

    alHeapInit(gAudioHeap, gAudioHeapMem, 0x38400);
    {
        typedef void (*Callback)(void);
        Callback callback;
        callback = AudioErrorStub;
        AudioSetErrorCallback(callback);
    }
    if (D_80000300 == 0) config.framesPerSecond = 50.0f;
    else config.framesPerSecond = 60.0f;
    config.outputRate = 22050;
    config.maxCmds = 0x1000;
    config.heap = gAudioHeap;
    config.waveRom = (u32)(unsigned long)D_00C871C0;
    config.fxType = 0;
    config.fxParams = 0;
    AudioInit(&config);
    SeqSetEffectVolume(0);
    SeqSetMusicVolume(0);
    size = SeqGetMemorySize((u32)(unsigned long)D_00C75030);
    data = alHeapDBAlloc(0, 0, gAudioHeap, 1, size);
    SeqOpen((u32)(unsigned long)D_00C75030, data, size);
    tableSize = SeqGetTableSize(SeqGetPlayer(), (u32)(unsigned long)D_00C84340);
    data = alHeapDBAlloc(0, 0, gAudioHeap, 1, tableSize);
    SeqLoadTable(SeqGetPlayer(), (u32)(unsigned long)D_00C84340, 0, data, tableSize);
    SeqStopAll();
    func_80050128();
}
/* OFFROAD_TRAILING_ZERO_PADDING */
