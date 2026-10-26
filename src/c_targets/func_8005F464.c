/* OFFROAD_TRAILING_ZERO_PADDING */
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
} SemanticBlockPfs;
extern int func_800678EC(SemanticBlockPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern unsigned short func_80066EB0(unsigned char *data, int count);
int func_8005F464(SemanticBlockPfs *pfs, unsigned char page_number,
                  unsigned short *sum, unsigned char bank) {
    int i;
    int result;
    unsigned char data[32];
    result = 0;
    pfs->activebank = bank;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = func_800666F0(pfs->queue, pfs->channel,
            page_number * 8 + i, data);
        if (result != 0) {
            pfs->activebank = 0;
            func_800678EC(pfs);
            return result;
        }
        *sum = *sum + func_80066EB0(data, sizeof(data));
    }
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    return result;
}
