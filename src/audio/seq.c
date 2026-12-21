/* Sequence system: memory, open and close, play and stop, volumes
 * (0x800512B0-0x80053500).
 * One retail object: a pad word follows it. */
/* module: 0x800512B0 0x80053500 */
/* ido: 5.3 */
/* section: .bss 0x8008B680 */
/* kmc-rodata: 0x80087BE0 */
#include "offroad_sequencer.h"
#include "offroad_types.h"
#include "offroad_synth.h"

extern s32 (*gSeqErrorCallback)(s32, s32);
extern s32 gSeqErrorCallbackArg;
extern s32 gSeqStartedFlag; /* set once here, never read */
extern void SeqTimerStart(void);
extern void SeqTimerStop(void);
extern void SeqStartTimer(void);
extern void SeqSystemInit(void);
extern void SeqStopTimer(void);
extern void SeqClose(void);
extern void SeqSystemExit(void);
extern s32 gSeqMemory;
extern s32 gSeqMemoryEnd;
extern s32 gSeqOwnsMemory;
extern void SeqFree(s32);
extern void SeqFreeMemory(void);
extern RomFile *gSeqBankFile;
extern SeqBank gSeqBank;
extern SynthBankInfo gSeqBankInfo;
extern SeqPlayer gSeqPlayerData;
extern s32 gSeqMemorySize;
extern void SeqAttachTrackData(SeqTrack *, SeqTrackData *);
extern void SeqPlayTagged(s32, s32);
extern void SeqRequestStop(s32, s32, s32);
extern void SeqDoStop(s32, s32, s32);
extern void SeqRequestStopAll(s32, s32);
extern void SeqDoStopAll(s32, s32);
extern void SeqDoSetEffectVolume(u8);
extern void SeqDoSetMusicVolume(u8);

#define sErrorCallback gSeqErrorCallback
#define sErrorCallbackArg gSeqErrorCallbackArg

/* Pass an error code to the callback set by SeqSetErrorCallback, if there is
 * one. */
void SeqReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}

/* Zero len bytes at dst. The address is an s32, like the memory addresses
 * SeqOpen keeps (retail SeqOpen passes it with no pointer conversion). */
void SeqClearMemory(s32 dst, s32 len)
{
    while (len--) {
        *(u8 *)dst++ = 0;
    }
}

#define sErrorCallback gSeqErrorCallback
#define sErrorCallbackArg gSeqErrorCallbackArg

/* Set the error callback and the first argument SeqReportError passes to it. */
void SeqSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}

/* The current sequence player (set up by SeqOpen). */
SeqPlayer *SeqGetPlayer(void)
{
    return gSeqPlayer;
}

/* 1 once SeqInit has run, 0 otherwise. */
s32 SeqIsInitialized(void)
{
    if (gSeqInitialized == 0) {
        return 0;
    }
    return 1;
}

/* 1 while an instrument file is open (SeqOpen), 0 otherwise. */
s32 SeqIsOpen(void)
{
    if (gSeqOpened == 0) {
        return 0;
    }
    return 1;
}

/* 1 if seqId is a valid sequence of the open file and has track data. */
s32 SeqIsLoaded(s32 seqId)
{
    if (seqId < 0 || seqId >= SeqGetNumSequences()) {
        return 0;
    }
    if (gSeqPlayer->bank->sequences[seqId].tracks == 0) {
        return 0;
    }
    return 1;
}

/* No callers: sets gSeqStartedFlag (next to gSeqInitialized and gSeqOpened, never
 * read) to 1 once. */
void SeqSetStartedFlag(void) {
    if (gSeqStartedFlag == 0) {
        gSeqStartedFlag = 1;
    }
}

/* Start the sequencer timer. */
void SeqStartTimer(void)
{
    SeqTimerStart();
}

/* Stop the sequencer timer. */
void SeqStopTimer(void)
{
    SeqTimerStop();
}

/* Returns 1 if the sequencer was not initialized yet. */
s32 SeqInit(void)
{
    s32 result;

    result = 0;
    if (gSeqInitialized == 0) {
        SeqDisableUpdates();
        if (gSeqTimerStarted == 0) {
            SeqStartTimer();
        }
        SeqSystemInit();
        gSeqInitialized = 1;
        result = 1;
    }
    return result;
}

/* Shut the sequencer down: close the open file and stop the timer when
 * stopTimer is set or gSeqTimerStarted is nonzero. */
void SeqExit(s32 stopTimer)
{
    if (SeqIsInitialized() != 0) {
        if (gSeqInitialized != 0) {
            if (gSeqOpened != 0) {
                SeqClose();
            }
            SeqSystemExit();
            gSeqInitialized = 0;
            if ((stopTimer | gSeqTimerStarted) != 0) {
                SeqStopTimer();
            }
        }
    }
}

/* Memory passed to or allocated by SeqOpen. */
s32 SeqGetMemory(void)
{
    return gSeqMemory;
}

/* End of the memory SeqOpen used. */
s32 SeqGetMemoryEnd(void)
{
    return gSeqMemoryEnd;
}

#define sOwnsMemory gSeqOwnsMemory
#define sMemory gSeqMemory

/* Free the sequencer memory if SeqOpen allocated it itself. */
void SeqFreeMemory(void)
{
    if (sOwnsMemory != 0) {
        if (sMemory != 0) {
            SeqFree(sMemory);
            sMemory = 0;
        }
        sOwnsMemory = 0;
    }
}

/* Close the open file: stop every sequence, run both drivers' exit hooks and
 * free the memory. */
void SeqClose(void)
{
    if (gSeqOpened != 0) {
        SeqStopAll();
        SeqDisableUpdates();
        ((SeqPlayerFunc)gSeqDrivers[0][SEQ_DRV_EXIT])(gSeqPlayer);
        ((SeqPlayerFunc)gSeqDrivers[1][SEQ_DRV_EXIT])(gSeqPlayer);
        SeqFreeMemory();
        gSeqOpened = 0;
    }
}

#define sBankFile gSeqBankFile
#define sBank gSeqBank
#define sBankInfo gSeqBankInfo
#define sPlayer gSeqPlayerData

/* Size of SynthBankInfo in the file. */
#define BANK_INFO_SIZE 0x18

#define ALIGN4_BITS(x) ((x) += (x) & 1, (x) += (x) & 2)

/* Memory SeqOpen needs for an SN64 file. The pointers set here are only used
 * to add up the size. */
s32 SeqGetMemorySize(s32 rom)
{
    u32 size;
    u32 i;

    if (rom == 0) {
        return 0;
    }
    sBankFile = RomFileOpen(rom);
    if (sBankFile == 0) {
        SeqReportError(SEQ_ERROR_OPEN);
        return gSeqOpened;
    }
    gSeqPlayer = &sPlayer;
    gSeqPlayer->numVoices = gSynthMaxVoices;
    gSeqPlayer->clock = (u32 *)&gSeqClock;
    gSeqPlayer->bank = &sBank;
    gSeqPlayer->info = &sBankInfo;
    if (RomFileRead(gSeqPlayer->bank, sizeof(SeqFileHeader), sBankFile) != sizeof(SeqFileHeader)) {
        SeqReportError(SEQ_ERROR_READ);
        return 0;
    }
    if (gSeqPlayer->bank->header.magic != *(s32 *)"SN64" || gSeqPlayer->bank->header.version != 2) {
        return 0;
    }
    if (RomFileRead(&sBankInfo, BANK_INFO_SIZE, sBankFile) != BANK_INFO_SIZE) {
        SeqReportError(SEQ_ERROR_READ);
        return 0;
    }
    RomFileClose(sBankFile);
    gSeqPlayer->info->data = (u8 *)8;
    size = gSeqPlayer->bank->header.size + 8;
    gSeqPlayer->instances = (void *)size;
    size += gSeqMaxInstances * sizeof(SeqInstance);
    gSeqPlayer->tracks = (void *)size;
    size += gSeqMaxTracks * sizeof(SeqTrack);
    gSeqPlayer->voices = (void *)size;
    size += gSeqPlayer->numVoices * sizeof(SynthVoice);
    gSeqPlayer->callbacks = (void *)size;
    size += gSeqMaxCallbacks * sizeof(SeqCallback);
    gSeqPlayer->tracksPerInstance = gSeqTracksPerInstance;
    for (i = 0; i < gSeqMaxInstances; i++) {
        size += gSeqMaxGates;
        ALIGN4_BITS(size);
        size += gSeqMaxCounters;
        ALIGN4_BITS(size);
        size += gSeqPlayer->tracksPerInstance;
        ALIGN4_BITS(size);
    }
    gSeqPlayer->stackDepth = gSeqStackDepth;
    for (i = 0; i < gSeqMaxTracks; i++) {
        size += gSeqPlayer->stackDepth * 4;
    }
    ALIGN4_BITS(size);
    return size;
}

#define sBankFile gSeqBankFile
#define sOwnsMemory gSeqOwnsMemory
#define sMemory gSeqMemory
#define sMemoryEnd gSeqMemoryEnd
#define sMemorySize gSeqMemorySize
#define sBank gSeqBank
#define sBankInfo gSeqBankInfo
#define sPlayer gSeqPlayerData

/* Size of SynthBankInfo in the file. */
#define BANK_INFO_SIZE 0x18

#define ALIGN4_BITS(x) ((x) += (x) & 1, (x) += (x) & 2)

/* Load an SN64 instrument file into `memory` and set up the player. Without
 * `memory` it tries SeqAlloc, which always fails.
 * `datalen` and the read result `n` are separate locals: IDO gives every local
 * a stack home in declaration order, so the frame size and spill slots follow
 * the declarations. */
s32 SeqOpen(s32 rom, s32 memory, s32 len)
{
    s32 i;
    u8 *trackSlot;
    u32 n;
    u32 size;
    s32 datalen;

    if (gSeqOpened != 0) {
        SeqClose();
    }
    if (memory == 0) {
        sOwnsMemory = 1;
        sMemory = SeqAlloc(len);
        if (sMemory == 0) {
            return gSeqOpened;
        }
    } else {
        sOwnsMemory = 0;
        sMemory = memory;
    }
    sMemorySize = len;
    SeqClearMemory(sMemory, sMemorySize);
    if (SeqIsInitialized() == 0) {
        SeqFreeMemory();
        return gSeqOpened;
    }
    if (rom == 0) {
        SeqFreeMemory();
        return gSeqOpened;
    }
    sBankFile = RomFileOpen(rom);
    if (sBankFile == 0) {
        SeqReportError(SEQ_ERROR_OPEN);
        SeqFreeMemory();
        return gSeqOpened;
    }
    gSeqPlayer = &sPlayer;
    gSeqPlayer->numVoices = gSynthMaxVoices;
    gSeqPlayer->clock = (u32 *)&gSeqClock;
    gSeqPlayer->bank = &sBank;
    gSeqPlayer->info = &sBankInfo;
    if (RomFileRead(gSeqPlayer->bank, sizeof(SeqFileHeader), sBankFile) != sizeof(SeqFileHeader)) {
        SeqReportError(SEQ_ERROR_READ);
        SeqFreeMemory();
        return 0;
    }
    if (gSeqPlayer->bank->header.magic != *(s32 *)"SN64" || gSeqPlayer->bank->header.version != 2) {
        SeqFreeMemory();
        return 0;
    }
    if (RomFileRead(&sBankInfo, BANK_INFO_SIZE, sBankFile) != BANK_INFO_SIZE) {
        SeqReportError(SEQ_ERROR_READ);
        SeqFreeMemory();
        return 0;
    }
    size = sMemory;
    size += size & 1;
    size += size & 2;
    size += size & 4;
    gSeqPlayer->info->data = (u8 *)size;
    size += gSeqPlayer->bank->header.size;
    datalen = gSeqPlayer->bank->header.size;
    if (gSeqPlayer->bank->header.compression == 0) {
        n = RomFileRead(gSeqPlayer->info->data, datalen, sBankFile);
        if (datalen != n) {
            SeqReportError(SEQ_ERROR_READ);
            SeqFreeMemory();
            return 0;
        }
        RomFileClose(sBankFile);
    } else {
        RomFileClose(sBankFile);
        if (SeqDecompress(gSeqPlayer->bank->header.compression, rom, sizeof(SeqFileHeader) + BANK_INFO_SIZE,
                          gSeqPlayer->info->data, gSeqPlayer->bank->header.size) < 0) {
            return 0;
        }
    }
    gSeqPlayer->instances = (SeqInstance *)size;
    size += gSeqMaxInstances * sizeof(SeqInstance);
    gSeqPlayer->tracks = (SeqTrack *)size;
    size += gSeqMaxTracks * sizeof(SeqTrack);
    gSeqPlayer->voices = (SynthVoice *)size;
    size += gSeqPlayer->numVoices * sizeof(SynthVoice);
    for (i = 0; i < gSeqPlayer->numVoices; i++) {
        gSeqPlayer->voices[i].unk1 = 1;
        gSeqPlayer->voices[i].index = i;
    }
    gSeqPlayer->callbacks = (void *)size;
    size += gSeqMaxCallbacks * sizeof(SeqCallback);
    gSeqPlayer->tracksPerInstance = gSeqTracksPerInstance;
    for (i = 0; i < gSeqMaxInstances; i++) {
        gSeqPlayer->instances[i].gates = (u8 *)size;
        size += gSeqMaxGates;
        ALIGN4_BITS(size);
        gSeqPlayer->instances[i].counters = (u8 *)size;
        size += gSeqMaxCounters;
        ALIGN4_BITS(size);
        n = gSeqPlayer->tracksPerInstance;
        gSeqPlayer->instances[i].tracks = (u8 *)size;
        trackSlot = (u8 *)size;
        size += n;
        ALIGN4_BITS(size);
        while (n--) {
            *trackSlot++ = SEQ_NO_TRACK;
        }
    }
    gSeqPlayer->stackDepth = gSeqStackDepth;
    for (i = 0; i < gSeqMaxTracks; i++) {
        gSeqPlayer->tracks[i].id = i;
        gSeqPlayer->tracks[i].stackBase = (u8 **)size;
        size += gSeqPlayer->stackDepth * 4;
        gSeqPlayer->tracks[i].stackEnd = (u8 **)size;
    }
    ALIGN4_BITS(size);
    ((SeqPlayerFunc)gSeqDrivers[0][SEQ_DRV_INIT])(gSeqPlayer);
    ((SeqPlayerFunc)gSeqDrivers[1][SEQ_DRV_INIT])(gSeqPlayer);
    sMemoryEnd = size;
    gSeqOpened = 1;
    SeqEnableUpdates();
    return 1;
}

/* Reset a track and take its settings from the song header, or from the
 * params fields that params->flags selects. */
void SeqInitTrack(SeqTrack *track, SeqTrackData *data, SeqTrackParams *params)
{
    s32 flags;

    track->active = 1;
    track->timed = 0;
    track->looped = 0;
    track->jumped = 0;
    track->noSustain = 1;
    track->soundClass = data->header->soundClass;
    track->driver = 1;
    track->numVoices = 0;
    track->ticksPerBeat = data->header->ticksPerBeat;
    track->tickFrac = 0;
    track->ticks = 0;
    track->time = 0;
    track->stack = track->stackBase;
    track->numLabels = data->header->numLabels;
    track->dataSize = data->header->dataSize;
    track->muteGroups = data->header->muteGroups;
    if (params == 0 || params->flags == 0) {
        flags = 0;
    } else {
        flags = params->flags;
    }
    if (flags & SEQ_PARAM_VOLUME) {
        track->volume = params->volume;
    } else {
        track->volume = data->header->volume;
    }
    if (flags & SEQ_PARAM_PAN) {
        track->pan = params->pan;
    } else {
        track->pan = data->header->pan;
    }
    if (flags & SEQ_PARAM_PROGRAM) {
        track->program = params->program;
    } else {
        track->program = data->header->program;
    }
    if (flags & SEQ_PARAM_PITCH_BEND) {
        track->pitchBend = params->pitchBend;
    } else {
        track->pitchBend = data->header->pitchBend;
    }
    if (flags & SEQ_PARAM_MUTE_GROUP) {
        if (track->muteGroups & (1 << params->muteGroup)) {
            track->muted = 1;
        } else {
            track->muted = 0;
        }
    } else {
        track->muted = 0;
    }
    if (flags & SEQ_PARAM_TEMPO) {
        track->tempo = params->tempo;
    } else {
        track->tempo = data->header->tempo;
    }
    track->tickRate = SeqCalcTickRate(SeqGetFrameRate(), track->ticksPerBeat, track->tempo);
    if (flags & SEQ_PARAM_DURATION) {
        track->endTime = track->time + params->duration;
        track->timed = 1;
    } else {
        track->timed = 0;
    }
    if (flags & SEQ_PARAM_LOOP) {
        track->looped = 1;
    } else {
        track->looped = 0;
    }
    if (flags & SEQ_PARAM_REVERB) {
        track->reverb = params->reverb;
    } else {
        track->reverb = data->header->reverb;
    }
}

/* Point a track at its command data and labels and read the delta time of its
 * first command. */
void SeqAttachTrackData(SeqTrack *track, SeqTrackData *data)
{
    track->maxData = data->header->dataSize;
    track->maxLabels = data->header->numLabels;
    track->data = data->data;
    track->cmd = SeqReadVarLen(track->data, &track->delta);
    track->labels = data->labels;
}

/* Start a sequence on the first free instance and return its handle, or 0.
 * With `hold` the tracks are set up stopped, for use through the handle.
 * Matching notes (IDO 5.3): the free-track test is written on
 * `gSeqPlayer->tracks + j` before `track` is assigned (retail computes the
 * address into v0 and copies it to s0); `if (count)` keeps count in one
 * register; declaration order sets the stack homes. */
s32 SeqStart(SeqEntry *entry, s32 seqId, s32 tag, s32 hold, SeqTrackParams *params)
{
    SeqTrack *track;
    u8 n;
    s16 left;
    SeqTrackData *data;
    u8 *ids;
    SeqInstance *inst;
    u8 j;
    u8 count;
    u8 i;

    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    SeqLock();
    n = (u8)gSeqMaxInstances;
    for (i = 0; i < n; i++) {
        if (!gSeqPlayer->instances[i].active) {
            break;
        }
    }
    if (i == n) {
        SeqUnlock();
        return 0;
    }
    inst = &gSeqPlayer->instances[i];
    n = (u8)gSeqMaxTracks;
    left = entry->numTracks;
    count = 0;
    ids = inst->tracks;
    for (j = 0; j < n; j++) {
        if ((gSeqPlayer->tracks + j)->active) {
            continue;
        }
        track = gSeqPlayer->tracks + j;
        data = &entry->tracks[count];
        track->instance = i;
        SeqInitTrack(track, data, params);
        SeqAttachTrackData(track, data);
        if (hold) {
            track->held = 1;
            track->stopped = 1;
        } else {
            track->held = 0;
            track->stopped = 0;
            inst->numPlaying++;
        }
        inst->numTracks++;
        gSeqPlayer->numActiveTracks++;
        *ids++ = j;
        count++;
        left--;
        if (left == 0) {
            break;
        }
    }
    if (count) {
        inst->seqId = seqId;
        inst->tag = tag;
        if (hold) {
            inst->held = 1;
            inst->state = SEQ_STATE_STOPPED;
        } else {
            inst->held = 0;
            inst->state = SEQ_STATE_PLAYING;
        }
        inst->volume = 0x80;
        inst->pan = 0x40;
        inst->active = 1;
        gSeqPlayer->numActive++;
    }
    SeqUnlock();
    if (count) {
        return i + 1;
    }
    return 0;
}

void SeqPlay(s32 seqId)
{
    SeqPlayTagged(seqId, 0);
}

void SeqPlayWithParams(s32 seqId, SeqTrackParams *params)
{
    SeqStart(&gSeqPlayer->bank->sequences[seqId], seqId, 0, 0, params);
}

/* 0: not loaded, 1: not playing, 2: stopped, 3: playing. */
s32 SeqGetState(s32 seqId)
{
    u8 count;
    SeqInstance *inst;
    s32 state;
    u8 i;

    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    state = 1;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    i = (u8)gSeqMaxInstances;
    if (count != 0) {
        while (i--) {
            if (inst->active) {
                if (seqId == inst->seqId) {
                    if (inst->state == SEQ_STATE_STOPPED) {
                        state = 2;
                    } else if (inst->state == SEQ_STATE_PLAYING) {
                        state = 3;
                    }
                }
                if (--count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return state;
}

/* Mark the instances of seqId stop-pending and queue a stop command (with a
 * voice release time when useRelease is set). */
void SeqRequestStop(s32 seqId, s32 useRelease, s32 release)
{
    u8 count;
    SeqInstance *inst;
    u8 i;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    if (seqId == inst->seqId) {
                        inst->stopPending = 1;
                        inst->pausePending = 0;
                        inst->resumePending = 0;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        if (useRelease) {
            SeqQueueCommand(SEQ_CMD_STOP_RELEASE);
            SeqQueueArgs(&release, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP);
        }
        SeqQueueArgs(&seqId, 4);
        SeqUnlock();
    }
}

/* Stop a sequence (queued; SeqRunStop runs it from the command queue). */
void SeqStop(s32 seqId)
{
    SeqRequestStop(seqId, 0, 0);
}

/* Stop with a given voice release time. */
void SeqStopWithRelease(s32 seqId, s32 release)
{
    SeqRequestStop(seqId, 1, release);
}

void SeqRunStop(void)
{
    s32 seqId;

    SeqReadArgs(&seqId, 4);
    SeqDoStop(seqId, 0, 0);
}

void SeqRunStopWithRelease(void)
{
    s32 seqId;
    s32 release;

    SeqReadArgs(&release, 4);
    SeqReadArgs(&seqId, 4);
    SeqDoStop(seqId, 1, release);
}

/* Stop every track of the stop-pending instances of seqId through its driver,
 * with a temporary voice release time when useRelease is set. */
void SeqDoStop(s32 seqId, s32 useRelease, s32 release)
{
    u8 i;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    SeqTrack *track;
    s32 saved;

    if (SeqIsLoaded(seqId) != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        i = (u8)gSeqMaxInstances;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            if (useRelease != 0) {
                saved = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (i--) {
                if (inst->active) {
                    if (seqId == inst->seqId && inst->stopPending) {
                        left = inst->numTracks;
                        inst->stopPending = 0;
                        id = inst->tracks;
                        slots = gSeqPlayer->tracksPerInstance;
                        while (slots--) {
                            if (*id != SEQ_NO_TRACK) {
                                track = &gSeqPlayer->tracks[*id];
                                gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                                if (--left == 0) {
                                    break;
                                }
                            }
                            id++;
                        }
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
            if (useRelease != 0) {
                SynthSetRelease(saved);
            }
        }
        SeqUnlock();
    }
}

/* Mark every active instance stop-pending and queue a stop-all command (with
 * a voice release time when useRelease is set). */
void SeqRequestStopAll(s32 useRelease, s32 release)
{
    u8 count;
    SeqInstance *inst;
    u8 i;

    if (SeqIsOpen() != 0) {
        SeqLock();
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        i = (u8)gSeqMaxInstances;
        if (count != 0) {
            while (i--) {
                if (inst->active) {
                    inst->stopPending = 1;
                    inst->pausePending = 0;
                    inst->resumePending = 0;
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        if (useRelease) {
            SeqQueueCommand(SEQ_CMD_STOP_ALL_RELEASE);
            SeqQueueArgs(&release, 4);
        } else {
            SeqQueueCommand(SEQ_CMD_STOP_ALL);
        }
        SeqUnlock();
    }
}

/* Stop every sequence (queued; SeqRunStopAll runs it from the command queue). */
void SeqStopAll(void)
{
    SeqRequestStopAll(0, 0);
}

/* Stop everything with a given voice release time. */
void SeqStopAllWithRelease(s32 release)
{
    SeqRequestStopAll(1, release);
}

void SeqRunStopAll(void)
{
    SeqDoStopAll(0, 0);
}

void SeqRunStopAllWithRelease(void)
{
    s32 release;

    SeqReadArgs(&release, 4);
    SeqDoStopAll(1, release);
}

/* Stop every track of the stop-pending instances through its driver, with a
 * temporary voice release time when useRelease is set. */
void SeqDoStopAll(s32 useRelease, s32 release)
{
    u8 n;
    u8 left;
    SeqInstance *inst;
    u8 *list;
    s32 tracksLeft;
    s32 slots;
    SeqTrack *track;
    s32 saved;

    if (SeqIsOpen() != 0) {
        SeqLock();
        n = (u8)gSeqMaxInstances;
        left = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (left != 0) {
            if (useRelease) {
                saved = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (n--) {
                if (inst->active && inst->stopPending) {
                    tracksLeft = inst->numTracks;
                    inst->stopPending = 0;
                    list = inst->tracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*list != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*list];
                            gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                            if (--tracksLeft == 0) {
                                break;
                            }
                        }
                        list++;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                inst++;
            }
            if (useRelease) {
                SynthSetRelease(saved);
            }
        }
        SeqUnlock();
    }
}

/* Retail never sets `active` here, so SeqOpCallback skips the new entry. */
void SeqAddCallback(u8 id, void (*func)(u8, s16))
{
    static u8 i;
    static u8 used;
    static SeqCallback *entry;

    if (SeqIsOpen() != 0) {
        SeqLock();
        used = gSeqPlayer->numCallbacks;
        i = (u8)gSeqMaxCallbacks;
        if (used != i) {
            entry = gSeqPlayer->callbacks;
            while (i--) {
                if (entry->active == 0) {
                    entry->id = id;
                    entry->value = 0;
                    entry->func = func;
                    gSeqPlayer->numCallbacks++;
                    break;
                }
                entry++;
            }
        }
        SeqUnlock();
    }
}

void SeqRemoveCallback(u8 id)
{
    static u8 i;
    static u8 left;
    static SeqCallback *entry;

    if (SeqIsOpen() != 0) {
        SeqLock();
        left = gSeqPlayer->numCallbacks;
        if (left != 0) {
            i = (u8)gSeqMaxCallbacks;
            entry = gSeqPlayer->callbacks;
            while (i--) {
                if (entry->active != 0) {
                    if (entry->id == id) {
                        entry->active = 0;
                        gSeqPlayer->numCallbacks--;
                        break;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                entry++;
            }
        }
        SeqUnlock();
    }
}

u8 SeqGetEffectVolume(void)
{
    if (SeqIsOpen() == 0) {
        return 0;
    }
    return gSeqEffectVolume;
}

u8 SeqGetMusicVolume(void)
{
    if (SeqIsOpen() == 0) {
        return 0;
    }
    return gSeqMusicVolume;
}

/* Set the master volume of every sound effect. */
void SeqSetEffectVolume(s8 volume)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_EFFECT_VOLUME);
    SeqQueueArgs(&volume, 1);
    SeqUnlock();
}

void SeqRunSetEffectVolume(void)
{
    u8 volume;

    SeqReadArgs(&volume, 1);
    SeqDoSetEffectVolume(volume);
}

/* Set the effect master volume and send each effect track a volume command
 * (its own volume, from a scratch buffer) so the driver applies it. */
void SeqDoSetEffectVolume(u8 volume)
{
    u8 n;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    u8 buf[4];
    SeqTrack *track;
    u8 *savedCmd;

    if (SeqIsOpen() != 0) {
        gSeqEffectVolume = volume;
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    left = inst->numTracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    id = inst->tracks;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (track->soundClass == SEQ_CLASS_EFFECT) {
                                savedCmd = track->cmd;
                                track->cmd = buf;
                                buf[0] = SEQ_OP_VOLUME;
                                track->cmd[1] = track->volume;
                                track->volume = 0;
                                gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
                                track->cmd = savedCmd;
                            }
                            if (--left == 0) {
                                break;
                            }
                        }
                        id++;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqUnlock();
    }
}

/* Set the master volume of every music track. */
void SeqSetMusicVolume(s8 volume)
{
    SeqLock();
    SeqQueueCommand(SEQ_CMD_MUSIC_VOLUME);
    SeqQueueArgs(&volume, 1);
    SeqUnlock();
}

void SeqRunSetMusicVolume(void)
{
    u8 volume;

    SeqReadArgs(&volume, 1);
    SeqDoSetMusicVolume(volume);
}

/* Set the music master volume and send each music track a volume command (its
 * own volume, from a scratch buffer) so the driver applies it. */
void SeqDoSetMusicVolume(u8 volume)
{
    u8 n;
    u8 count;
    SeqInstance *inst;
    s32 left;
    u8 *id;
    s32 slots;
    u8 buf[4];
    SeqTrack *track;
    u8 *savedCmd;

    if (SeqIsOpen() != 0) {
        gSeqMusicVolume = volume;
        SeqLock();
        n = gSeqMaxInstances;
        count = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (count != 0) {
            while (n--) {
                if (inst->active) {
                    left = inst->numTracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    id = inst->tracks;
                    while (slots--) {
                        if (*id != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*id];
                            if (track->soundClass == SEQ_CLASS_MUSIC) {
                                savedCmd = track->cmd;
                                track->cmd = buf;
                                buf[0] = SEQ_OP_VOLUME;
                                track->cmd[1] = track->volume;
                                track->volume = 0;
                                gSeqDrivers[track->driver][SEQ_OP_VOLUME](track);
                                track->cmd = savedCmd;
                            }
                            if (--left == 0) {
                                break;
                            }
                        }
                        id++;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                inst++;
            }
        }
        SeqUnlock();
    }
}

/* Nonzero when the synthesizer mixes in stereo. */
s32 SynthGetStereo(void)
{
    return gSynthStereo;
}

/* Set stereo (nonzero) or mono output. */
void SynthSetStereo(u8 stereo)
{
    gSynthStereo = stereo;
}
