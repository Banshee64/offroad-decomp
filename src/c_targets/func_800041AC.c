/* kmc-flags: -g */
/* Start an animation script on an object: take an AnimState from the free list, put it on the active list and set the first model (an alpha op first is applied and skipped). Returns the state, 0 when the pool is empty. */
#include "offroad_object.h"
extern AnimState *gAnimFreeList,*gAnimActiveList;
AnimState *AnimStart(SceneObject *object,s32 *script)
{
    AnimState *entry=gAnimFreeList;
    AnimState *next;
    if(!entry)return 0;
    next=entry->next;
    entry->pc=0;entry->obj=object;
    entry->script=script;entry->next=gAnimActiveList;
    entry->timer=script[1];object->model=(SceneModel *)script[2];
    gAnimActiveList=entry;gAnimFreeList=next;
    if(entry->timer&0x10000000){
        object->alpha=script[2]|0x60000000;
        entry->pc++;
        entry->timer=script[3];object->model=(SceneModel *)script[4];
    }
    return entry;
}
