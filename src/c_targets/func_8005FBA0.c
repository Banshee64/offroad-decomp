#include "offroad_names.h"
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticFindPfs;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    unsigned short start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticFindDir;
extern int func_80067550(SemanticFindPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
int osPfsFindFile(SemanticFindPfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name, int *file_number) {
    int directory_index;
    int i;
    SemanticFindDir directory;
    int result;
    int failed;
    result = func_80067550(pfs);
    if (result == 2) return result;
    for (directory_index = 0; directory_index < pfs->dir_size;
         directory_index++) {
        result = func_800666F0(pfs->queue, pfs->channel,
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
