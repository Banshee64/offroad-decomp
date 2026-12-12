#include "offroad_names.h"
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
extern void alFilterNew(void *, void *, void *, int);
extern void alSavePull(void);
extern void alSaveParam(void);
void alSaveNew(SemanticSave *save) {
    alFilterNew(save, alSavePull, alSaveParam, 3);
    save->dram_output = 0;
    save->first = 1;
}
