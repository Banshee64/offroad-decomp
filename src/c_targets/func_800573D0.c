/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

/* Read len bytes from the file position into dst (waits for the DMA) and
 * advance the position. */
s32 RomFileRead(void *dst, s32 len, RomFile *file)
{
    AudioReadRom(file->pos, dst, len);
    file->pos += len;
    return len;
}
