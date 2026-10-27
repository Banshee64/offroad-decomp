/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct ObjectLink {
    struct ObjectLink *next;
    u32 *object;
} ObjectLink;

extern ObjectLink *D_800928E4, *D_80106720;
extern s32 D_80096A34;
extern u16 D_80102208;
extern u32 func_800041AC(u32 *, u32);

/* Take a link from the free list, push it on the active list for object,
   stamp the object with the next serial and inherit fields from owner. */
ObjectLink *func_8003BDAC(u32 *object, u32 *owner, u32 flags)
{
    ObjectLink *link = D_800928E4;
    ObjectLink *head = D_80106720;
    ObjectLink *next = link->next;

    D_80096A34++;
    link->next = head;
    link->object = object;
    D_80106720 = link;
    object[6] = (D_80102208++ << 16) | 0x1000 | flags;
    object[15] = 0;
    object[17] = 0;
    D_800928E4 = next;
    object[22] = func_800041AC(object, object[21]);
    object[2] = (u32)(unsigned long)owner;
    object[10] = owner[10];
    object[11] = owner[11];
    return link;
}
