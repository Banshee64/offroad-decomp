#include "offroad_names.h"
typedef struct SemanticPiQueue SemanticPiQueue;
extern SemanticPiQueue D_800D53F8;
extern int osSendMesg(SemanticPiQueue *queue, void *message, int flags);
void __osPiRelAccess(void) {
    osSendMesg(&D_800D53F8, 0, 0);
}
