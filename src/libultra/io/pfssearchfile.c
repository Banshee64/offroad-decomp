/* libultra: osPfsFindFile. One retail object (pfssearchfile.o in the SDK archive). */
/* module: 0x8005FBA0 0x8005FD30 */
#include "offroad_names.h"
#include "offroad_os.h"

extern int __osCheckId(OSPfs *pfs);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
/* osPfsFindFile: search the Controller Pak directory for a matching
 * company/game code and (optional) names; file number or -1. */
int osPfsFindFile(OSPfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name, int *file_number) {
    int directory_index;
    int i;
    __OSDir directory;
    int result;
    int failed;
    result = __osCheckId(pfs);
    if (result == 2) return result;
    for (directory_index = 0; directory_index < pfs->dir_size;
         directory_index++) {
        result = __osContRamRead(pfs->queue, pfs->channel,
            pfs->dir_table + directory_index, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code == company_code &&
            directory.game_code == game_code) {
            failed = 0;
            if (game_name != 0) {
                for (i = 0; i < 16; i++) {
                    if (directory.game_name[i] != game_name[i]) {
                        failed = 1;
                        break;
                    }
                }
            }
            if (ext_name != 0 && !failed) {
                for (i = 0; i < 4; i++) {
                    if (directory.ext_name[i] != ext_name[i]) {
                        failed = 1;
                        break;
                    }
                }
            }
            if (!failed) {
                *file_number = directory_index;
                return result;
            }
        }
    }
    *file_number = -1;
    return 5;
}
