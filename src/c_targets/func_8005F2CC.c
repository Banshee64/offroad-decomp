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
} SemanticReleasePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticReleasePage;
typedef struct { SemanticReleasePage page[128]; } SemanticReleaseInode;
extern long __osBlockSum(SemanticReleasePfs *pfs, unsigned char page_number,
                         unsigned short *sum, unsigned char bank);
long __osPfsReleasePages(SemanticReleasePfs *pfs, SemanticReleaseInode *inode,
                   unsigned char start_page, unsigned short *sum,
                   unsigned char bank, SemanticReleasePage *last_page,
                   int flag) {
    SemanticReleasePage next_page;
    SemanticReleasePage old_page;
    long result;
    int offset;
    result = 0;
    next_page = inode->page[start_page];
    if (next_page.value != 1)
        offset = (next_page.fields.bank > 0) ? 1 : pfs->inode_start_page;
    else
        offset = (bank > 0) ? 1 : pfs->inode_start_page;
    if (next_page.fields.page < offset && next_page.value != 1) return 3;
    *last_page = next_page;
    if (flag == 1) inode->page[start_page].value = 3;
    result = __osBlockSum(pfs, start_page, sum, bank);
    if (result != 0) return result;
    if (next_page.value == 1) return 0;
    while (next_page.value >= pfs->inode_start_page) {
        old_page = next_page;
        next_page = inode->page[next_page.fields.page];
        inode->page[old_page.fields.page].value = 3;
        result = __osBlockSum(pfs, old_page.fields.page, sum, bank);
        if (result != 0) return result;
        if (next_page.fields.bank != bank) break;
    }
    if (next_page.value >= pfs->inode_start_page) {
        inode->page[next_page.fields.page].value = 3;
    }
    *last_page = next_page;
    return 0;
}
