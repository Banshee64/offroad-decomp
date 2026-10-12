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
} SemanticClearPfs;
extern int func_800678EC(SemanticClearPfs *pfs);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int func_8005F00C(SemanticClearPfs *pfs, int page_number,
                  unsigned char *data, unsigned char bank) {
    int i;
    int result;
    result = 0;
    pfs->activebank = bank;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = func_80066AD0(pfs->queue, pfs->channel,
            page_number * 8 + i, data, 0);
        if (result != 0) break;
    }
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    return result;
}
