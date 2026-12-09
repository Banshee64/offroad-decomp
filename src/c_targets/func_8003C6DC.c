/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 *gMarkerTemplatesPtr;
extern u32 *gMarkers[];
extern u32 *gMarkerRacers[];
extern u16 gObjSerial;
extern s32 gMarkerTexels;
extern s32 gMarkerPalette;
extern u8 D_801E36B8[];
extern u32 *ObjAlloc(s32);
extern void ObjAdd(u32 *, u8 *, s32, s32);

/* Create the marker object for slot (from template 3 - slot), attached to
   source; positioned 64 units above the source's reference point. */
void MarkerCreate(s32 slot, u32 *source)
{
    u32 *object = ObjAlloc(gMarkerTemplatesPtr[3 - slot]);

    if (object != 0) {
        u32 *owner;
        u16 serial;

        gMarkers[slot] = object;
        gMarkerRacers[slot] = source;
        owner = (u32 *)source[4];
        object[5] |= 0x4006;
        serial = gObjSerial;
        object[6] = (serial << 16) | 0x1000;
        ((float *)object)[12] = ((float *)owner)[12];
        {
            float y = ((float *)owner)[13] + ((float *)owner[21])[5];

            y += 64.0f;
            ((float *)object)[13] = y;
        }
        ((float *)object)[14] = ((float *)owner)[14];
        gObjSerial = serial + 1;
        object[15] = 0;
        object[17] = 0;
        object[18] = (u32)D_801E36B8;
        object[19] = gMarkerTexels;
        object[20] = gMarkerPalette;
        object[2] = (u32)owner;
        ObjAdd(object, (u8 *)owner, gMarkerTexels, gMarkerPalette);
    }
}
