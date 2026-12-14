/* kmc-flags: -g */
#include "offroad_types.h"
extern int osPfsReadWriteFile(void *, u32, int, int, int, void *);
/* Read the first 0x800 bytes of note *fileNoPtr into buffer. */
int PakReadNote(void *pfs, u32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 0, 0, 0x800, buffer);
    return result;
}
