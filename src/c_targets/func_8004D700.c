/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
extern OSMesgQueue gSiQueue;
extern int osContStartReadData(OSMesgQueue *);
extern int osPfsDeleteFile(OSPfs *, u16, u32, char *game_name, char *ext_name);
/* PadStartRead: start a controller read on the SI queue. PakDeleteNote: delete
   the note an OSPfsState describes. */
int PadStartRead(void) {
    int result;
    OSMesgQueue *queue = &gSiQueue;
    result = osContStartReadData(queue);
    return result;
}
int PakDeleteNote(OSPfs *pfs, OSPfsState *record) {
    int result = osPfsDeleteFile(pfs, record->company_code, record->game_code, record->game_name, record->ext_name);
    return result;
}
