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
extern SemanticViContext D_80085DB0[2];
extern SemanticViContext *D_80085E10;
extern SemanticViContext *D_80085E14;
extern SemanticViMode D_80085E30;
extern SemanticViMode D_80085E80;
extern SemanticViMode D_80085ED0;
extern void func_80061790(void *address, int size);
extern void func_8005E110(void);
void func_80066270(void) {
    func_80061790(D_80085DB0, sizeof(D_80085DB0));
    D_80085E10 = &D_80085DB0[0];
    D_80085E14 = &D_80085DB0[1];
    D_80085E14->retraceCount = 1;
    D_80085E10->retraceCount = 1;
    D_80085E14->frameBuffer = (void *)0x80000000;
    D_80085E10->frameBuffer = (void *)0x80000000;
    if (osTvType == 0) D_80085E14->mode = &D_80085E80;
    else if (osTvType == 2) D_80085E14->mode = &D_80085ED0;
    else D_80085E14->mode = &D_80085E30;
    D_80085E14->state = 0x20;
    D_80085E14->control = D_80085E14->mode->control;
    while (*(volatile unsigned int *)0xA4400010 > 10) {
    }
    *(volatile unsigned int *)0xA4400000 = 0;
    func_8005E110();
}
