/* ido: 5.3 */
/* kmc-rodata: 0x80087BE0 8 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

extern RomFile *gSeqBankFile;
extern SeqBank gSeqBank;
extern SynthBankInfo gSeqBankInfo;
extern SeqPlayer gSeqPlayerData;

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
