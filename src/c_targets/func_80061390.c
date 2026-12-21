#include "offroad_names.h"
#include "offroad_os.h"
/* __osPiRelAccess: release the PI access queue (__osPiAccessQueue is
 * __osPiAccessQueue). */
void __osPiRelAccess(void) {
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
