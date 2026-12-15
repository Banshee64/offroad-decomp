#include "offroad_object.h"
/* Empty hit hook: RacerCollideProps calls it with (object, racer) for a prop
   that is not breakable, RacerCollideObjects for an object it does not knock away. */
void RacerHitObjStub(SceneObject *object, Racer *racer) {
}
