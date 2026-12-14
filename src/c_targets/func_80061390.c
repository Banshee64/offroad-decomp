#include "offroad_names.h"
typedef struct SemanticPiQueue SemanticPiQueue;
extern SemanticPiQueue D_800D53F8;
extern int osSendMesg(SemanticPiQueue *queue, void *message, int flags);
/* __osPiRelAccess: release the PI access queue (D_800D53F8 is
 * __osPiAccessQueue). */
void __osPiRelAccess(void) {
    osSendMesg(&D_800D53F8, 0, 0);
}
