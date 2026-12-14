/* kmc-flags: -g */
#include "offroad_object.h"
extern SceneObject *gObjActiveSentinel, *gObjDormantSentinel;
extern s32 gObjDeactivateFar, gObjDeactivateNear;
extern u32 gObjFlagActive;

/* Walk the active list and move every object whose view depth for view axis
   (viewDepth[axis]), widened by its model's radius, lies outside
   gObjDeactivateNear..gObjDeactivateFar to the dormant list, clearing
   gObjFlagActive (the previous node gets the link in next and link).
   Labels as in ObjActivateInside: visit is entered both from the restart
   and after each move, with the list test kept in both places. */
void ObjDeactivateOutside(s32 axis)
{
    SceneObject *previous = gObjActiveSentinel;
    SceneObject *destination = gObjDormantSentinel;
    s32 high = gObjDeactivateFar;
    SceneObject *record;
    u32 value;
    s32 radius;
    SceneModel *model;
    u32 temporary;
    s32 *key;
    SceneObject *next;
again:
    value = (u32)previous->next;
    if (!value) return;
visit:
    record = (SceneObject *)value;
    model = record->model;
    key = &record->viewDepth[axis];
    radius = (s32)model->radius;
    value = *key;
    if ((s32)value >= 0) {
        value -= (u32)radius;
        temporary = high < (s32)value;
        if (temporary) goto remove;
        previous = record;
        goto again;
    }
    value += (u32)radius;
    if (gObjDeactivateNear < (s32)value) {
        previous = record;
        goto again;
    }
remove:
    temporary = gObjFlagActive;
    value = record->flags;
    next = destination->next;
    value &= ~temporary;
    record->flags = value;
    value = (u32)record->next;
    previous->link = (SceneObject *)value;
    previous->next = (SceneObject *)value;
    record->next = next;
    destination->next = record;
    if (value) goto visit;
}
