#ifndef OFFROAD_OBJECT_LIFECYCLE_H
#define OFFROAD_OBJECT_LIFECYCLE_H
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

/* The list-management routines walk SceneObjects: next (main list), listNext
 * (the secondary lists) and flags, and count 0x1000 objects per section
 * (OBJ_SECTION, the tag's section byte). */
extern SceneObject *D_8007F848, *D_8007F84C;
extern SceneObject *D_8007F874, *D_8007F878;
extern void func_8004C524(SceneObject *, SceneObject *);
#endif
