#include "offroad_names.h"
typedef struct {
    unsigned int instruction1;
    unsigned int instruction2;
    unsigned int instruction3;
    unsigned int instruction4;
} SemanticExceptionVector;
extern int osTvType;
extern int D_8000030C;
extern char D_8000031C[];
extern unsigned long long osClockRate;
extern int D_80085AB8;
extern unsigned int D_8012C260;
extern SemanticExceptionVector D_800685D0;
extern void func_80061790(void *address, int size);
extern void osInvalICache(void *address, int size);
extern void osWritebackDCache(void *address, int size);
extern int func_80066390(unsigned int address, unsigned int *value);
extern int func_80066420(unsigned int address, unsigned int value);
extern unsigned int func_80068F20(void);
extern void func_80069000(unsigned int value);
extern void func_80069010(unsigned int value);
extern void func_80069020(void);
extern int func_80068350(unsigned int address, unsigned int *value);
void osInitialize(void) {
    unsigned int pifData;
    unsigned int clock = 0;
    D_8012C260 = 1;
    func_80069010(func_80068F20() | 0x20000000);
    func_80069000(0x01000800);
    while (func_80066390(0x1FC007FC, &pifData)) {
    }
    while (func_80066420(0x1FC007FC, pifData | 8)) {
    }
    *(SemanticExceptionVector *)0x80000000 = D_800685D0;
    *(SemanticExceptionVector *)0x80000080 = D_800685D0;
    *(SemanticExceptionVector *)0x80000100 = D_800685D0;
    *(SemanticExceptionVector *)0x80000180 = D_800685D0;
    osWritebackDCache((void *)0x80000000, 0x190);
    osInvalICache((void *)0x80000000, 0x190);
    func_80069020();
    func_80068350(4, &clock);
    clock &= ~0xF;
    if (clock != 0) osClockRate = clock;
    osClockRate = osClockRate * 3 / 4;
    if (D_8000030C == 0) func_80061790(D_8000031C, 0x40);
    if (osTvType == 0) D_80085AB8 = 49656530;
    else if (osTvType == 2) D_80085AB8 = 48628316;
    else D_80085AB8 = 48681812;
}
