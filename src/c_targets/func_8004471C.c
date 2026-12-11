#include "offroad_scene.h"

/* Reset a model instance without releasing its mesh or free-list linkage. */
void VehObjReset(RacerBody *object)
{
    u32 flags = object->flags;
    float *auxiliary = object->dims;
    float height;

    object->link = 0;
    object->listNext = 0;
    object->slot = 0;
    object->prevSlot = 0;
    object->angle[0] = 0;
    object->angle[1] = 0;
    object->angle[2] = 0;
    object->task = 0;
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
    object->flags = flags & ~0x20000000U;

    height = auxiliary[0];
    object->wheel[0].pos.y = height;
    object->wheel[0].restY = height;
    object->wheel[1].pos.y = height;
    object->wheel[1].restY = height;
    height = auxiliary[1];
    object->wheel[2].pos.y = height;
    object->wheel[2].restY = height;
    object->wheel[3].pos.y = height;
    object->wheel[3].restY = height;
}
