typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    int dram_output;
    int first;
} SemanticSave;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80065F70(void);
extern void func_80066070(void);
void func_800635B8(SemanticSave *save) {
    func_80064F50(save, func_80065F70, func_80066070, 3);
    save->dram_output = 0;
    save->first = 1;
}
