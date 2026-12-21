/* Sequence services: errors, memory, timer, ROM files, debug dumps, command
 * queue (0x80057140-0x80057DB0).
 * One retail object: a pad word follows it. */
/* module: 0x80057140 0x80057DB0 */
/* ido: 5.3 */
#include "offroad_sequencer.h"
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_synth.h"

typedef s32 (*SeqDecompressFunc)(u8, s32, s32, void *, s32);

extern void (*gAudioErrorCallback)();
extern void (*gAudioErrorCallback)(char *message, s32 arg1, s32 arg2);
extern SeqDecompressFunc gSeqDecompressor;
extern s32 (*gSeqDecompressor)(u8, s32, s32, void *, s32);
extern s32 gSeqLockDepth;
extern s32 gSeqSavedInterrupts;
extern s32 SeqDisableInterrupts(s32 *);
extern void SeqRestoreInterrupts(s32);
extern s32 gSeqTickCount;
extern u32 gSeqClockFrac;
extern void SeqRunCommands(void);
extern void SeqUpdateTracks(void);
extern RomFile gRomFile;
extern s32 gRomFileUnusedWord; /* the word after gRomFile (8 bytes); only RomFileUnused3 returns its address */
extern char gSeqDebugInstanceStr[128];
extern char gSeqDebugTrackStr[128];
extern char gSeqDebugVoiceStr[128];
extern char gSeqDebugReleasingStr[128];
extern volatile s32 gSeqNumCmds;
extern s32 gSeqCmdQueueFull;
extern u8 gSeqCmds[];
extern u8 *gSeqCmdArgsEnd;
extern u8 gSeqCmdArgs[];
extern u8 *gSeqCmdNextArg;
extern void (*gSeqCmdFuncs[])(void);

/* Register the function AudioReportError calls. */
void AudioSetErrorCallback(void (*callback)())
{
    gAudioErrorCallback = callback;
}

/* Pass a message and two values on to the error callback, if one is set. */
void AudioReportError(char *message, s32 arg1, s32 arg2)
{
    if (gAudioErrorCallback != 0) {
        gAudioErrorCallback(message, arg1, arg2);
    }
}

/* Register the function SeqDecompress calls. */
void SeqSetDecompressor(SeqDecompressFunc func)
{
    gSeqDecompressor = func;
}

/* Returns a negative value on failure. The game sets no decompressor. */
s32 SeqDecompress(u8 compression, s32 file, s32 offset, void *dst, s32 size)
{
    if (gSeqDecompressor != 0) {
        return gSeqDecompressor(compression, file, offset, dst, size);
    }
    return -1;
}

/* Empty: the sequencer needs no system setup. */
void SeqSystemInit(void)
{
}

/* Empty: the sequencer needs no system shutdown. */
void SeqSystemExit(void)
{
}

/* Audio heap allocator stub: the game always passes its own heap, so the
   sequencer never gets memory here (callers treat 0 as failure). */
s32 SeqAlloc(s32 size)
{
    return 0;
}

/* Empty: SeqAlloc never allocates, so there is nothing to free. */
void SeqFree(s32 memory)
{
}

/* Stop SeqTick from running commands and tracks (SeqInit and SeqClose turn
 * updates off; SeqOpen turns them back on). */
void SeqDisableUpdates(void)
{
    gSeqUpdatesEnabled = 0;
}

/* Let SeqTick run the queued commands and the tracks again. */
void SeqEnableUpdates(void)
{
    gSeqUpdatesEnabled = 1;
}

#define sLockDepth gSeqLockDepth
#define sSavedInterrupts gSeqSavedInterrupts

/* Disable interrupts; calls nest. */
void SeqLock(void)
{
    s32 depth = sLockDepth;
    sLockDepth = depth + 1;
    if (depth == 0) {
        sSavedInterrupts = SeqDisableInterrupts(&sLockDepth);
    }
}

#define sLockDepth gSeqLockDepth
#define sSavedInterrupts gSeqSavedInterrupts

/* Leave a SeqLock section; the outermost unlock restores the saved
 * interrupts. */
void SeqUnlock(void)
{
    if (--sLockDepth == 0) {
        SeqRestoreInterrupts(sSavedInterrupts);
    }
}

/* Sequencer updates per second. */
s16 SeqGetFrameRate(void)
{
    return 120;
}

/* Ticks per update in 16.16 fixed point. */
s32 SeqCalcTickRate(s16 frameRate, s16 ticksPerBeat, s16 tempo)
{
    return (u64)((s64)tempo * 0x10000 * ticksPerBeat) / 60 / frameRate;
}

#define sTickCount gSeqTickCount
#define sClockFrac gSeqClockFrac

/* Called 120 times a second: advance the millisecond clock by 8 1/3 (16.16
 * fixed point), then run the queued commands and the tracks. gSeqClock is
 * volatile: its address is handed to the player. */
s32 SeqTick(void)
{
    sTickCount++;
    sClockFrac += 0x85555;
    gSeqClock += sClockFrac >> 16;
    sClockFrac &= 0xFFFF;
    if (gSeqUpdatesEnabled != 0) {
        SeqRunCommands();
        SeqUpdateTracks();
    }
    return 0;
}

/* Mark the sequencer timer started (updates stay off until SeqEnableUpdates). */
void SeqTimerStart(void)
{
    gSeqUpdatesEnabled = 0;
    gSeqTimerStarted = 1;
}

/* Mark the sequencer timer stopped. */
void SeqTimerStop(void)
{
    gSeqTimerStarted = 0;
}

/* No callers: a stub that always returns 1 (next to the RomFile functions). */
s32 RomFileUnused1(s32 arg0) {
    return 1;
}

/* There is one RomFile, so only one file can be open at a time. */
RomFile *RomFileOpen(s32 rom)
{
    RomFile *file = &gRomFile;

    file->base = rom;
    file->pos = rom;
    return file;
}

/* Read len bytes from the file position into dst (waits for the DMA) and
 * advance the position. */
s32 RomFileRead(void *dst, s32 len, RomFile *file)
{
    AudioReadRom(file->pos, dst, len);
    file->pos += len;
    return len;
}

/* Move the file position: ROM_SEEK_SET from the file start, ROM_SEEK_CUR from
 * the current position. Always returns 0. */
s32 RomFileSeek(RomFile *file, s32 offset, s32 whence)
{
    if (whence == ROM_SEEK_SET) {
        file->pos = file->base + offset;
    } else if (whence == ROM_SEEK_CUR) {
        file->pos += offset;
    }
    return 0;
}

s32 RomFileTell(RomFile *file)
{
    return file->pos;
}

/* Empty: ROM files need no closing. The unnamed stubs after it have no
 * callers; the SeqDebug functions fill strings with one 0/1 character per
 * instance, track or voice. */
void RomFileClose(RomFile *file)
{
}

s32 RomFileUnused2(s32 arg0)
{
    return 1;
}

s32 *RomFileUnused3(s32 arg0)
{
    return &gRomFileUnusedWord;
}

s32 RomFileUnused4(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    return 0;
}

void RomFileUnused5(s32 arg0)
{
}

char *SeqDebugInstances(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSeqMaxInstances > 0x7F ? 0x7F : gSeqMaxInstances;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugInstanceStr[i] = player->instances[i].active ? '1' : '0';
        }
        gSeqDebugInstanceStr[n] = 0;
    }
    return gSeqDebugInstanceStr;
}

char *SeqDebugTracks(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSeqMaxTracks > 0x7F ? 0x7F : gSeqMaxTracks;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugTrackStr[i] = player->tracks[i].active ? '1' : '0';
        }
        gSeqDebugTrackStr[n] = 0;
    }
    return gSeqDebugTrackStr;
}

s32 SeqDebugTrackVolume(s32 index)
{
    SeqPlayer *player = SeqGetPlayer();

    if (player != 0) {
        return player->tracks[index].volume;
    }
    return -1;
}

char *SeqDebugVoices(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSynthMaxVoices > 0x7F ? 0x7F : gSynthMaxVoices;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugVoiceStr[i] = player->voices[i].active ? '1' : '0';
        }
        gSeqDebugVoiceStr[n] = 0;
    }
    return gSeqDebugVoiceStr;
}

char *SeqDebugReleasing(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSynthMaxVoices > 0x7F ? 0x7F : gSynthMaxVoices;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugReleasingStr[i] = player->voices[i].releasing ? '1' : '0';
        }
        gSeqDebugReleasingStr[n] = 0;
    }
    return gSeqDebugReleasingStr;
}

/* Copy len bytes from src to dst. */
void SeqCopyBytes(u8 *dst, u8 *src, s32 len)
{
    while (len--) {
        *dst++ = *src++;
    }
}

#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sCmds gSeqCmds

/* Queue a command id; flag an overflow when the queue is full. */
void SeqQueueCommand(s32 cmd)
{
    if (sQueueFull == 0) {
        if (sNumCmds < 0x200) {
            sCmds[sNumCmds++] = cmd;
            return;
        }
        sQueueFull = 1;
    }
}

#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sArgsEnd gSeqCmdArgsEnd
#define sArgs gSeqCmdArgs

/* Append a command argument to the queue; drop the command on overflow. */
void SeqQueueArgs(void *data, s32 len)
{
    if (sQueueFull == 0) {
        if (sArgs - sArgsEnd + 0x2000 >= len) {
            SeqCopyBytes(sArgsEnd, data, len);
            sArgsEnd += len;
        } else {
            if (sNumCmds > 0) {
                sNumCmds--;
            }
            sQueueFull = 1;
        }
    }
}

#define sNextArg gSeqCmdNextArg

/* Copy the next len bytes of queued command arguments into dst (used by the
 * SeqRun* command handlers). */
void SeqReadArgs(void *dst, s32 len)
{
    SeqCopyBytes(dst, sNextArg, len);
    sNextArg += len;
}

#define sCmdFuncs gSeqCmdFuncs
#define sNumCmds gSeqNumCmds
#define sQueueFull gSeqCmdQueueFull
#define sArgsEnd gSeqCmdArgsEnd
#define sArgs gSeqCmdArgs
#define sCmds gSeqCmds
#define sNextArg gSeqCmdNextArg

/* Run the queued commands, then reset the queue. */
void SeqRunCommands(void)
{
    s32 i;

    sQueueFull = 0;
    sNextArg = sArgs;
    for (i = 0; i < sNumCmds; i++) {
        sCmdFuncs[sCmds[i]]();
    }
    SeqLock();
    sNumCmds = 0;
    sArgsEnd = sArgs;
    SeqUnlock();
}
