/* kmc-flags: -g */
#include "offroad_scene.h"
extern SceneObject *ObjAlloc(u32 *);
extern u32 gTrackObjImageBase, gTrackObjPaletteTable, gTrackObjPaletteBase;
/* ObjAlloc an object for a track item, give it the track object sheet (palette
   table, palette base, image base) and clear flags 0x23000000. */
SceneObject *TrackObjCreate(u32 *description)
{
    SceneObject *object = ObjAlloc(description);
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
