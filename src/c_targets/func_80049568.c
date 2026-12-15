/* kmc-flags: -g */
#include "offroad_track.h"
#include "offroad_object.h"
extern u32 gTrackObjImageBase, gTrackObjPaletteTable, gTrackObjPaletteBase;
/* ObjAlloc an object for a track item, give it the track object sheet (palette
   table, palette base, image base) and clear flags 0x23000000. */
SceneObject *TrackObjCreate(TrackItem *description)
{
    SceneObject *object = ObjAlloc((u32 *)description); /* flags and model lead the item, as in a template */
    u32 imageBase, paletteTable, paletteBase, flags;
    paletteTable = gTrackObjPaletteTable;
    flags = object->flags;
    imageBase = gTrackObjImageBase;
    paletteBase = gTrackObjPaletteBase;
    object->paletteTable = paletteTable;
    object->imageBase = imageBase;
    object->paletteBase = paletteBase;
    if (flags & 0x23000000) object->flags = flags & ~0x23000000;
    return object;
}
