/* ido: 5.3 */
#include "offroad_sequencer.h"

extern RomFile D_8008B6B0;

/* There is one RomFile, so only one file can be open at a time. */
RomFile *RomFileOpen(s32 rom)
{
    RomFile *file = &D_8008B6B0;

    file->base = rom;
    file->pos = rom;
    return file;
}
