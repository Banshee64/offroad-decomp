#include "offroad_types.h"

extern void *D_800969A4;

int func_80028854(OffroadSchedulerItem *item) {
    return D_800969A4 == (void *)item->unk1C;
}
