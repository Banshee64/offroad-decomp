#include "offroad_names.h"
#include "offroad_os.h"
/* __osPiRelAccess: release the PI access queue (D_800D53F8 is
 * __osPiAccessQueue). */
void __osPiRelAccess(void) {
    osSendMesg(&D_800D53F8, 0, 0);
}
