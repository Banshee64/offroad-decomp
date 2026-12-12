#include "offroad_names.h"
typedef struct {
    int unk0;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
} Target;

extern Target *D_80084D00;

void __freeParam(Target *target) {
    target->unk0 = D_80084D00->unk2C;
    D_80084D00->unk2C = (int)target;
}
