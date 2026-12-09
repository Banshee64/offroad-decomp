/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x14];
    float unk14;
} Model;

typedef struct Obj Obj;
struct Obj {
    u8 unk0[0x8];
    Obj *owner;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    u32 tag;
    u8 unk1C[0x30 - 0x1C];
    float pos[3];
    u32 angle[3];
    u32 sheet;
    s32 image;
    s32 palette;
    Model *model;
};

typedef struct {
    u8 unk0[0x10];
    Obj *body;
    u8 unk14[0x2F4 - 0x14];
} Racer; /* 0x2F4 bytes */
extern s32 *gMarkerTemplatesPtr;
extern Obj *gMarkers[];
extern Racer *gMarkerRacers[];
extern u16 gObjSerial;
extern s32 gMarkerTexels;
extern s32 gMarkerPalette;
extern u8 D_801E36B8[];
extern Obj *ObjAlloc(s32);
extern void ObjAdd(Obj *, Obj *, s32, s32);

/* Create the marker object for slot (from template 3 - slot), attached to
   the source racer's body; positioned 64 units above the body's model
   reference height. */
void MarkerCreate(s32 slot, Racer *source)
{
    Obj *object = ObjAlloc(gMarkerTemplatesPtr[3 - slot]);

    if (object != 0) {
        Obj *owner;
        u16 serial;

        gMarkers[slot] = object;
        gMarkerRacers[slot] = source;
        owner = source->body;
        object->flags |= 0x4006;
        serial = gObjSerial;
        object->tag = (serial << 16) | 0x1000;
        object->pos[0] = owner->pos[0];
        {
            float y = owner->pos[1] + owner->model->unk14;

            y += 64.0f;
            object->pos[1] = y;
        }
        object->pos[2] = owner->pos[2];
        gObjSerial = serial + 1;
        object->angle[0] = 0;
        object->angle[2] = 0;
        object->sheet = (u32)D_801E36B8;
        object->image = gMarkerTexels;
        object->palette = gMarkerPalette;
        object->owner = owner;
        ObjAdd(object, owner, gMarkerTexels, gMarkerPalette);
    }
}
