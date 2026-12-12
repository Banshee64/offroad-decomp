/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqFileRom;
extern s32 gSeqFileRefs;
extern RomFile *gSeqFile;

#define sFileRom gSeqFileRom
#define sFileRefs gSeqFileRefs
#define sFile gSeqFile

/* Open the SSEQ file, or add a reference if it is already open. */
s32 SeqFileOpen(void)
{
    if (sFileRefs == 0) {
        sFile = RomFileOpen(sFileRom);
        if (sFile == 0) {
            SeqLoadReportError(SEQ_ERROR_OPEN);
            return 0;
        }
    }
    sFileRefs++;
    return 1;
}
