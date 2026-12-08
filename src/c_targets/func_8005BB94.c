/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqFileHeader D_8008DF10;
extern SeqPlayer *D_8008DF30;
extern s32 D_8008DF34;
extern s32 D_8008DF38;
extern RomFile *D_8008DF48;
extern s32 D_8008DF4C;
extern s32 D_8008DF50;

#define sFileHeader D_8008DF10
#define sPlayer D_8008DF30
#define sFileRom D_8008DF34
#define sNumSequences D_8008DF38
#define sFile D_8008DF48
#define sDataOffset D_8008DF4C
#define sTableLoaded D_8008DF50

/* Load the sequence table of an SSEQ file into `table`. Returns its size. */
s32 SeqLoadTable(SeqPlayer *player, s32 rom, s32 keepOpen, void *table)
{
    s32 result;
    s32 size;
    s32 read;

    sTableLoaded = 0;
    sFileRom = rom;
    result = 0;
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
        sNumSequences = sFileHeader.numSequences;
        result = sFileHeader.size;
        sPlayer->bank->sequences = table;
        if (sFileHeader.compression == 0) {
            size = sFileHeader.size;
            read = RomFileRead(sPlayer->bank->sequences, size, sFile);
            if (size != read) {
                SeqLoadReportError(SEQ_ERROR_READ);
                return 0;
            }
            sDataOffset = sFileHeader.size + sizeof(SeqFileHeader);
        } else {
            if (SeqDecompress(sFileHeader.compression, sFileRom, sizeof(SeqFileHeader), sPlayer->bank->sequences,
                              sFileHeader.size) < 0) {
                return 0;
            }
            sDataOffset = sFileHeader.compressedSize + sizeof(SeqFileHeader);
        }
        if (keepOpen != 1) {
            SeqFileClose();
        }
        sTableLoaded = 1;
    }
    return result;
}

void SeqCloseTable(void)
{
    SeqFileClose();
    sTableLoaded = 0;
}
