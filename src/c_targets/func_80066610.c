#include "offroad_names.h"
#include "offroad_os.h"
void __osSiRelAccess(void) { osSendMesg(&__osSiAccessQueue, 0, 0); }
/* __osSiRelAccess: gives the SI access token back to __osSiAccessQueue. */
