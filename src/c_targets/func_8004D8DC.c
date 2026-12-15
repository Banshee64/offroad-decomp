/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* Read the first 0x800 bytes of note *fileNoPtr into buffer. */
s32 PakReadNote(OSPfs *pfs, s32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 0, 0, 0x800, buffer);
    return result;
}
