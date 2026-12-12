/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 gSeqFileRefs;
extern RomFile *gSeqFile;

#define sFileRefs gSeqFileRefs
#define sFile gSeqFile

/* Drop a reference to the SSEQ file. */
void SeqFileClose(void)
{
    if (sFileRefs == 1) {
        RomFileClose(sFile);
    }
    if (sFileRefs > 0) {
        sFileRefs--;
    }
}
