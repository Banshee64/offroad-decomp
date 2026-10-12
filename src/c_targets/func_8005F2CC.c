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
extern long func_8005F464(SemanticReleasePfs *pfs, unsigned char page_number,
                         unsigned short *sum, unsigned char bank);
long func_8005F2CC(SemanticReleasePfs *pfs, SemanticReleaseInode *inode,
                   unsigned char start_page, unsigned short *sum,
                   unsigned char bank, SemanticReleasePage *last_page,
                   int flag) {
    SemanticReleasePage next_page;
    SemanticReleasePage old_page;
    long result;
    unsigned int initial_page;
    register int offset __asm__("$3");
    result = 0;
    next_page = inode->page[start_page];
    initial_page = next_page.value;
    if (initial_page != 1) {
        if (next_page.fields.bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
    } else {
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
    }
    if (next_page.fields.page < offset && next_page.value != 1) return 3;
    __asm__ ("" : : "r"(initial_page));
    *last_page = next_page;
    if (flag == 1) inode->page[start_page].value = 3;
    result = func_8005F464(pfs, start_page, sum, bank);
    if (result != 0) return result;
    if (next_page.value == 1) return 0;
    while (next_page.value >= pfs->inode_start_page) {
        old_page = next_page;
        next_page = inode->page[next_page.fields.page];
        inode->page[old_page.fields.page].value = 3;
        result = func_8005F464(pfs, old_page.fields.page, sum, bank);
        if (result != 0) return result;
        if (next_page.fields.bank != bank) break;
    }
    if (next_page.value >= pfs->inode_start_page) {
        inode->page[next_page.fields.page].value = 3;
    }
    *last_page = next_page;
    return 0;
}
