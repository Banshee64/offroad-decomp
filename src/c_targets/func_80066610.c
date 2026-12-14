#include "offroad_names.h"
extern char __osSiAccessQueue;
extern void osSendMesg(void *queue, int count, int state);
void __osSiRelAccess(void) { osSendMesg(&__osSiAccessQueue, 0, 0); }
/* __osSiRelAccess: gives the SI access token back to __osSiAccessQueue. */
