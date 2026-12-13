/* kmc-flags: -g */
#include "offroad_scene.h"

/* A truck body (RacerBody) popped from the body pool and filled from the
 * truck's 17-word template (gTruckModels[id].resource): flags, model,
 * paletteTable, dims, frontZ, frontY, wheel[0..1].pos.z, rearZ, rearY,
 * wheel[2..3].pos.z, wheel[0..3].pos.x, partModel. Retail copies the four
 * wheel z words with integer loads and stores (the x words and the axle
 * offsets go through the FPU), so those four are copied as u32 words. */
#define BODY_WORD(field) (*(u32 *)&(field))

extern RacerBody *gVehObjFreeList;
extern RacerBody *gObjLastAlloc;

/* Pop one runtime object and initialize it from the 17-word model template.
 * As in the retail routine, the caller must supply a nonempty free list. */
RacerBody *VehObjAlloc(u32 *template)
{
    RacerBody *object = gVehObjFreeList;
    float *auxiliary;
    void *auxiliaryMesh;
    float height;

    gVehObjFreeList = (RacerBody *)object->next;
    object->flags = *template++;
    object->model = (SceneModel *)*template++;
    object->paletteTable = *template++;
    object->dims = (float *)*template++;
    object->frontZ = *(float *)template++;
    object->frontY = *(float *)template++;
    BODY_WORD(object->wheel[0].pos.z) = *template++;
    BODY_WORD(object->wheel[1].pos.z) = *template++;
    object->rearZ = *(float *)template++;
    object->rearY = *(float *)template++;
    BODY_WORD(object->wheel[2].pos.z) = *template++;
    BODY_WORD(object->wheel[3].pos.z) = *template++;
    object->wheel[0].pos.x = *(float *)template++;
    object->wheel[1].pos.x = *(float *)template++;
    object->wheel[2].pos.x = *(float *)template++;
    object->wheel[3].pos.x = *(float *)template;
    auxiliaryMesh = (void *)template[1];
    auxiliary = object->dims;

    object->next = 0;
    object->link = 0;
    object->listNext = 0;
    object->slot = 0;
    object->prevSlot = 0;
    object->tag = 0;
    object->kind = 0;
    object->angle[0] = 0;
    object->angle[1] = 0;
    object->angle[2] = 0;
    object->task = 0;
    object->alpha = 255;
    object->steerAngle = 0;
    object->frontSpin = 0;
    object->rearSpin = 0;
    object->chassisAngle[0] = 0;
    object->chassisAngle[1] = 0;
    object->chassisAngle[2] = 0;
    object->wheel[0].sprites = 0;
    object->wheel[1].sprites = 0;
    object->wheel[2].sprites = 0;
    object->wheel[3].sprites = 0;
    object->pos.x = 0;
    object->pos.y = 0;
    object->pos.z = 0;
    object->chassisPos.x = 0;
    object->chassisPos.y = 0;
    object->chassisPos.z = 0;
    object->partModel = auxiliaryMesh;

    height = auxiliary[0];
    object->wheel[0].pos.y = height;
    object->wheel[0].restY = height;
    object->wheel[1].pos.y = height;
    object->wheel[1].restY = height;
    height = auxiliary[1];
    gObjLastAlloc = object;
    object->wheel[2].pos.y = height;
    object->wheel[2].restY = height;
    object->wheel[3].pos.y = height;
    object->wheel[3].restY = height;
    return object;
}
