#ifndef OFFROAD_OBJECT_LIFECYCLE_H
#define OFFROAD_OBJECT_LIFECYCLE_H
#include "offroad_scheduler_matching.h"

/* Only the prefix used by the list-management routines is established here. */
typedef struct OffroadListObject {
    struct OffroadListObject *next;
    struct OffroadListObject *nextSecondary;
    u8 unknown08[0xC];
    u32 flags;
    u8 unknown18;
    u8 counterIndex;
    u8 unknown1A[2];
} OffroadListObject;
#ifndef OFFROAD_HOST_TEST
typedef char OffroadListObjectSizeCheck[(sizeof(OffroadListObject) == 0x1C) ? 1 : -1];
#endif
extern OffroadListObject *D_8007F834, *D_8007F838;
extern OffroadListObject *D_8007F848, *D_8007F84C;
extern OffroadListObject *D_8007F864, *D_8007F868, *D_8007F86C;
extern OffroadListObject *D_8007F870, *D_8007F874, *D_8007F878;
extern u32 D_8007F95C, D_8007F96C, D_8007F970;
extern int *D_80082784;
extern int D_800D52D0;
extern void func_80004278(OffroadListObject *);
extern void func_800284F0(OffroadListObject *);
extern void func_8004CC7C(OffroadListObject *);
extern void func_8004C524(OffroadListObject *, OffroadListObject *);
#endif
