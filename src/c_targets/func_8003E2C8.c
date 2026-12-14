/* kmc-flags: -g */
#include "offroad_scene.h"
extern s32 gNumPlayers;
extern u32 gTrackSectionCount, gWindowAheadCount[], gWindowBackCount[], gWindowBackEndId[];
extern SceneObject *gObjActiveList;

/* Finds the first player whose timer window has not closed and returns the live
   object tagged with id, or id itself when there is none. */
u32 ObjFindTagged(u32 id, u32 now)
{
    s32 i;
    s32 elapsed;
    SceneObject *object;
    u32 key;

    for (i = 0; i < gNumPlayers; i++) {
        elapsed = now - gWindowBackEndId[i];
        if (elapsed < 0) elapsed += gTrackSectionCount;
        elapsed -= gWindowBackCount[i];
        if ((s32)gWindowAheadCount[i] >= elapsed) break;
    }
    if (i < gNumPlayers) {
        key = (id << 16) | 0x8000;
        for (object = gObjActiveList; object; object = object->next) {
            if (key == object->tag) return (u32)object;
        }
    }
    return id;
}
