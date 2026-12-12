#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned char type;
    unsigned char pad01[3];
    unsigned int control;
} SemanticViMode;
typedef struct {
    unsigned short state;
    unsigned short retraceCount;
    void *frameBuffer;
    SemanticViMode *mode;
    unsigned int control;
    char pad10[0x20];
} SemanticViContext;
extern int osTvType;
extern SemanticViContext __osViContexts[2];
extern SemanticViContext *D_80085E10;
extern SemanticViContext *D_80085E14;
extern SemanticViMode osViModeNtscLan1;
extern SemanticViMode osViModePalLan1;
extern SemanticViMode osViModeMpalLan1;
extern void bzero(void *address, int size);
extern void __osViSwapContext(void);
void __osViInit(void) {
    bzero(__osViContexts, sizeof(__osViContexts));
    D_80085E10 = &__osViContexts[0];
    D_80085E14 = &__osViContexts[1];
    D_80085E14->retraceCount = 1;
    D_80085E10->retraceCount = 1;
    D_80085E14->frameBuffer = (void *)0x80000000;
    D_80085E10->frameBuffer = (void *)0x80000000;
    if (osTvType == 0) D_80085E14->mode = &osViModePalLan1;
    else if (osTvType == 2) D_80085E14->mode = &osViModeMpalLan1;
    else D_80085E14->mode = &osViModeNtscLan1;
    D_80085E14->state = 0x20;
    D_80085E14->control = D_80085E14->mode->control;
    while (*(volatile unsigned int *)0xA4400010 > 10) {
    }
    *(volatile unsigned int *)0xA4400000 = 0;
    __osViSwapContext();
}
