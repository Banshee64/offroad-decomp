/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_object.h"

/* A truck body (RacerBody) popped from the body pool and filled from the
 * truck's 17-word template (gTruckModels[id].resource): flags, model,
 * paletteTable, dims, frontZ, frontY, wheel[0..1].model, rearZ, rearY,
 * wheel[2..3].model, wheel[0..3].x, partModel. */

/* Pop one runtime object and initialize it from the 17-word model template.
 * As in the retail routine, the caller must supply a nonempty free list. */
RacerBody *VehObjAlloc(u32 *template)
{
    RacerBody *object = (RacerBody *)gVehObjFreeList; /* bodies extend the object head */
    float *auxiliary;
    void *auxiliaryMesh;
    float height;

    gVehObjFreeList = object->next;
    object->flags = *template++;
    object->model = (SceneModel *)*template++;
    object->paletteTable = *template++;
    object->dims = (float *)*template++;
    object->frontZ = *(float *)template++;
    object->frontY = *(float *)template++;
    object->wheel[0].model = (void *)*template++;
    object->wheel[1].model = (void *)*template++;
    object->rearZ = *(float *)template++;
    object->rearY = *(float *)template++;
    object->wheel[2].model = (void *)*template++;
    object->wheel[3].model = (void *)*template++;
    object->wheel[0].x = *(float *)template++;
    object->wheel[1].x = *(float *)template++;
    object->wheel[2].x = *(float *)template++;
    object->wheel[3].x = *(float *)template;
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
    object->wheel[0].y = height;
    object->wheel[0].restY = height;
    object->wheel[1].y = height;
    object->wheel[1].restY = height;
    height = auxiliary[1];
    gObjLastAlloc = (SceneObject *)object;
    object->wheel[2].y = height;
    object->wheel[2].restY = height;
    object->wheel[3].y = height;
    object->wheel[3].restY = height;
    return object;
}
