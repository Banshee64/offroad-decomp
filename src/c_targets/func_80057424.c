/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

s32 RomFileSeek(RomFile *file, s32 offset, s32 whence)
{
    if (whence == ROM_SEEK_SET) {
        file->pos = file->base + offset;
    } else if (whence == ROM_SEEK_CUR) {
        file->pos += offset;
    }
    return 0;
}

s32 RomFileTell(RomFile *file)
{
    return file->pos;
}
