/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_8008DF34;
extern s32 D_8008DF3C;
extern RomFile *D_8008DF48;

#define sFileRom D_8008DF34
#define sFileRefs D_8008DF3C
#define sFile D_8008DF48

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
