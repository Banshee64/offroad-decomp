/* kmc-flags: -g */
/* Retain a referenced companion while an associated slot is active; otherwise
 * release it and clear all matching slot references. */
#include "offroad_types.h"
extern void func_8004C4AC(u32 *);
void func_80040990(u32 *object)
{
    u32 *companion = (u32 *)object[19];
    u32 *parent = (u32 *)companion[2];
    u32 *slot;
    s32 i;
    for (i = 0; i < 4; i++) {
        slot = &object[i * 26];
        if (slot[0x16C / 4] == (u32)companion && (slot[0x118 / 4] & 0x80000000)) {
            ((float *)companion)[12] = ((float *)parent)[12];
            ((float *)companion)[13] = ((float *)parent)[13];
            ((float *)companion)[14] = ((float *)parent)[14];
            companion[15] = parent[15];
            companion[16] = parent[16];
            companion[17] = parent[17];
            return;
        }
    }
    object[0] &= 0xFDFFFFFF;
    func_8004C4AC(companion);
    object[19] = 0;
    for (i = 0; i < 4; i++) {
        slot = &object[i * 26];
        if (slot[0x16C / 4] == (u32)companion) {
            slot[0x16C / 4] = 0;
            slot[0x178 / 4] = -1;
        }
    }
}
