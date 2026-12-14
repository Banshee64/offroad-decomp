/* kmc-flags: -g */
#include "offroad_scene.h"
extern s32 gNumRacers;
extern Racer gRacers[];
extern u32 gObjFlagCameraSettled;
extern SceneObject *gRacerObjs[];
extern void ObjAdd(SceneObject *);

/* Resets every racer: clears its object state and the four lap-split slots. */
void RacerResetAll(void)
{
    s32 i;
    Racer *record;
    SceneObject *object;

    for (i = 0; i < gNumRacers; i++) {
        object = gRacerObjs[i];
        record = &gRacers[i];
        object->slot = 0;
        object->progress = 0;
        object->flags &= ~gObjFlagCameraSettled;
        record->wheel[0].groundKey = -1;
        record->wheel[0].groundObj = 0; record->wheel[0].groundTri = 0;
        record->wheel[1].groundKey = -1;
        record->wheel[1].groundObj = 0; record->wheel[1].groundTri = 0;
        record->wheel[2].groundKey = -1;
        record->wheel[2].groundObj = 0; record->wheel[2].groundTri = 0;
        record->wheel[3].groundKey = -1;
        record->wheel[3].groundObj = 0; record->wheel[3].groundTri = 0;
        record->flags = 0;
        ObjAdd(object);
    }
}
