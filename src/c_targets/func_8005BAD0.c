/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqFileHeader D_8008DF10;
extern SeqPlayer *D_8008DF30;
extern s32 D_8008DF34;
extern RomFile *D_8008DF48;

#define sFileHeader D_8008DF10
#define sPlayer D_8008DF30
#define sFileRom D_8008DF34
#define sFile D_8008DF48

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
