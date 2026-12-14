/* ido: 5.3 */
/* kmc-rodata: 0x80087BE8 8 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

typedef void (*SeqPlayerFunc)(SeqPlayer *);

extern RomFile *gSeqBankFile;
extern s32 gSeqOwnsMemory;
extern s32 gSeqMemory;
extern s32 gSeqMemoryEnd;
extern s32 gSeqMemorySize;
extern SeqBank gSeqBank;
extern SynthBankInfo gSeqBankInfo;
extern SeqPlayer gSeqPlayerData;
extern void SeqClearMemory(s32, s32);
extern void SeqFreeMemory(void);
extern void SeqClose(void);
extern s32 SeqAlloc(s32);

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
