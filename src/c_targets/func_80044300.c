/* kmc-flags: -g */
#include "offroad_scene.h"

extern SceneObject *gObjPool, *gObjActiveSentinel;
extern SceneObject *D_8007F7A0; /* set to gObjActiveSentinel here; no other C reference */
extern SceneObject **gObjFreeListPtr;
extern u32 gObjSortEnabled, gObjActiveList, gObjDormantHead, D_80096144;
extern u32 gObjList100[], gObjList200[], gPickupList[], gPropObjList;
extern u32 gObjOrphanList[], gTrackObjList, gObjList2000[], gObjList4000[], D_80103AEC;
extern u32 D_800949B8[16], gObjSlotRotMtx[16]; /* D_800949B8: only cleared here */
extern float D_8007F8F8, D_8007F8F0, D_8007F82C; /* only used here: 82C = 8F0, 824 = (s32)8F8 */
extern s32 D_8007F824;

/* Reset the object pool: chain all 1600 objects into the free list with
 * flags cleared, empty the active, dormant and per-kind object lists, clear
 * the slot rotation matrix and its companion table, and set up the
 * D_8007F7xx/8xx words. */
void ObjPoolInit(void)
{
    SceneObject **link = gObjFreeListPtr;
    SceneObject *record = gObjPool;
    int i;
    u32 clearFlags;
    SceneObject *active;
    float initialValue;
    i = 1599;
    clearFlags = 0;
    for (; i != 0; i--) {
        *link = record;
        link = &record->next;
        record->flags = clearFlags;
        record++;
    }
    *link = record;
    record->flags = clearFlags;
    record->next = 0;
    gObjSortEnabled = clearFlags;
    gObjActiveList = 0;
    gObjDormantHead = 0;
    D_80096144 = 0;
    gObjList100[1] = 0;
    gObjList200[1] = 0;
    gPickupList[1] = 0;
    gPropObjList = 0;
    gObjOrphanList[1] = 0;
    gTrackObjList = 0;
    gObjList2000[1] = 0;
    gObjList4000[1] = 0;
    D_80103AEC = 0;
    for (i = 15; i != -1; i--) {
        gObjSlotRotMtx[i] = 0;
        D_800949B8[i] = 0;
    }
    active = gObjActiveSentinel;
    initialValue = D_8007F8F0;
    D_8007F824 = (s32)D_8007F8F8;
    D_8007F7A0 = active;
    D_8007F82C = initialValue;
}
