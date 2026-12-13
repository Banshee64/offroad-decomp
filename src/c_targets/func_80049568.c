/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *ObjAlloc(u32 *);
extern u32 gTrackObjImageBase, gTrackObjPaletteTable, gTrackObjPaletteBase;
u32 *TrackObjCreate(u32 *description)
{
    u32 *object = ObjAlloc(description);
    u32 a, b, c, f;
    b = gTrackObjPaletteTable;
    f = object[5];
    a = gTrackObjImageBase;
    c = gTrackObjPaletteBase;
    object[18] = b;
    object[20] = a;
    object[19] = c;
    if (f & 0x23000000) object[5] = f & ~0x23000000;
    return object;
}
