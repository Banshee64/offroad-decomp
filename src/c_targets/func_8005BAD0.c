/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqFileHeader gSeqFileHeader;
extern SeqPlayer *gSeqLoadPlayer;
extern s32 gSeqFileRom;
extern RomFile *gSeqFile;

#define sFileHeader gSeqFileHeader
#define sPlayer gSeqLoadPlayer
#define sFileRom gSeqFileRom
#define sFile gSeqFile

/* Select an SSEQ file and return the size of its sequence table. */
s32 SeqGetTableSize(SeqPlayer *player, s32 rom)
{
    s32 result = 0;

    sFileRom = rom;
    sPlayer = player;
    if (sPlayer != 0) {
        if (SeqFileOpen() == 0) {
            SeqLoadReportError(SEQ_ERROR_OPEN);
            return 0;
        }
        if (RomFileSeek(sFile, 0, ROM_SEEK_SET) != 0) {
            SeqLoadReportError(SEQ_ERROR_SEEK);
            return 0;
        }
        if (RomFileRead(&sFileHeader, sizeof(SeqFileHeader), sFile) != sizeof(SeqFileHeader)) {
            SeqLoadReportError(SEQ_ERROR_READ);
            return 0;
        }
        result = sFileHeader.size;
        SeqFileClose();
    }
    return result;
}
