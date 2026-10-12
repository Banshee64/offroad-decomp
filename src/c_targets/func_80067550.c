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
} SemanticCheckIdPfs;
extern int func_800678EC(SemanticCheckIdPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
int func_80067550(SemanticCheckIdPfs *pfs) {
    int i;
    unsigned char temp[32];
    int result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) {
        if (result != 2) return result;
        result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
        if (result != 0) return result;
    }
    for (i = 0; i < 32; i++) {
        if (pfs->id[i] != temp[i]) return 2;
    }
    return 0;
}
