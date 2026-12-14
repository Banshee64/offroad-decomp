/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *ObjAlloc(u32 *);
extern u32 gTrackObjImageBase, gTrackObjPaletteTable, gTrackObjPaletteBase;
/* ObjAlloc an object for a track item, give it the track object sheet (palette
   table, palette base, image base) and clear flags 0x23000000. */
u32 *TrackObjCreate(u32 *description)
{
    u32 *object = ObjAlloc(description);
    u32 imageBase, paletteTable, paletteBase, flags;
    paletteTable = gTrackObjPaletteTable;
    flags = object[5];
    imageBase = gTrackObjImageBase;
    paletteBase = gTrackObjPaletteBase;
    object[18] = paletteTable;
    object[20] = imageBase;
    object[19] = paletteBase;
    if (flags & 0x23000000) object[5] = flags & ~0x23000000;
    return object;
}
