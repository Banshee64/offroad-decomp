/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 D_8008DF3C;
extern RomFile *D_8008DF48;

#define sFileRefs D_8008DF3C
#define sFile D_8008DF48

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
