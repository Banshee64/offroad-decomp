#ifndef OFFROAD_OBJECT_LIFECYCLE_H
#define OFFROAD_OBJECT_LIFECYCLE_H
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

/* The list-management routines walk SceneObjects: next (main list), listNext
 * (the secondary lists) and flags, and count 0x1000 objects per section
 * (OBJ_SECTION, the tag's section byte). */
extern SceneObject *D_8007F834, *D_8007F838;
extern SceneObject *D_8007F848, *D_8007F84C;
extern SceneObject *D_8007F864, *D_8007F868, *D_8007F86C;
extern SceneObject *D_8007F870, *D_8007F874, *D_8007F878;
extern u32 D_8007F95C, D_8007F96C, D_8007F970;
extern int *D_80082784;
extern int D_800D52D0;
extern void func_80004278(SceneObject *);
extern void func_800284F0(SceneObject *);
extern void func_8004CC7C(SceneObject *);
extern void func_8004C524(SceneObject *, SceneObject *);
#endif
