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
} SemanticDeclarePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticDeclarePage;
typedef struct { SemanticDeclarePage page[128]; } SemanticDeclareInode;
extern int __osClearPage(SemanticDeclarePfs *pfs, int page_number,
                        unsigned char *data, unsigned char bank);
int __osPfsDeclearPage(SemanticDeclarePfs *pfs, SemanticDeclareInode *inode,
                  int file_size_in_pages, int *first_page,
                  unsigned char bank, int *decleared, int *last_page) {
    int j;
    int start_page;
    int old_page;
    unsigned char data[32];
    int i;
    int result;
    int offset;
    result = 0;
    offset = 1;
    if (bank == 0) offset = pfs->inode_start_page;
    for (j = offset; j < 128; j++) {
        if (inode->page[j].value == 3) break;
    }
    if (j == 128) {
        *first_page = -1;
        return result;
    }
    for (i = 0; i < 32; i++) data[i] = 0;
    start_page = j;
    *decleared = 1;
    old_page = j++;
    while (file_size_in_pages > *decleared && j < 128) {
        if (inode->page[j].value == 3) {
            inode->page[old_page].fields.bank = bank;
            inode->page[old_page].fields.page = j;
            result = __osClearPage(pfs, old_page, data, bank);
            if (result != 0) return result;
            old_page = j;
            (*decleared)++;
        }
        j++;
    }
    *first_page = start_page;
    if (j == 128) {
        if (file_size_in_pages > *decleared) {
            *last_page = old_page;
            return result;
        }
    }
    inode->page[old_page].value = 1;
    result = __osClearPage(pfs, old_page, data, bank);
    *last_page = 0;
    return result;
}
