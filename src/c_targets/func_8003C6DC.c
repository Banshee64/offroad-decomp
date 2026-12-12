/* kmc-flags: -g */
#include "offroad_scene.h"

extern s32 *gMarkerTemplatesPtr;
extern SceneObject *gMarkers[];
extern Racer *gMarkerRacers[];
extern u16 gObjSerial;
extern s32 gMarkerPaletteBase;
extern s32 gMarkerImageBase;
extern u8 gMarkerPaletteTable[];
extern SceneObject *ObjAlloc(s32);
extern void ObjAdd(SceneObject *, SceneObject *, s32, s32);

/* Create the marker object for slot (from template 3 - slot), attached to
   the source racer's body; positioned 64 units above the body's model
   reference height. */
void MarkerCreate(s32 slot, Racer *source)
{
    SceneObject *object = ObjAlloc(gMarkerTemplatesPtr[3 - slot]);

    if (object != 0) {
        SceneObject *owner;
        u16 serial;

        gMarkers[slot] = object;
        gMarkerRacers[slot] = source;
        owner = (SceneObject *)source->body;
        object->flags |= 0x4006;
        serial = gObjSerial;
        object->tag = (serial << 16) | 0x1000;
        object->pos.x = owner->pos.x;
        {
            float y = owner->pos.y + owner->model->max.y;

            y += 64.0f;
            object->pos.y = y;
        }
        object->pos.z = owner->pos.z;
        gObjSerial = serial + 1;
        object->angle[0] = 0;
        object->angle[2] = 0;
        object->paletteTable = (s32)gMarkerPaletteTable;
        object->paletteBase = gMarkerPaletteBase;
        object->imageBase = gMarkerImageBase;
        object->slot = (s32)owner;
        ObjAdd(object, owner, gMarkerPaletteBase, gMarkerImageBase);
    }
}
