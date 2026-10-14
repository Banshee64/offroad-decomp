/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef struct {
    u32 unk0_31 : 1;
    u32 active : 1;
    u32 unk0_0 : 30;
    u8 unk4[0x14];
} Entry;

extern u32 D_80084B04;
extern u8 *D_8008B67C;

Entry *func_80054D30(s32 arg0)
{
    Entry *entry;

    if (arg0 > 0 && (u32)arg0 <= D_80084B04) {
        entry = (Entry *)(*(u8 **)(D_8008B67C + 0x18) + ((arg0 - 1) & 0xFF) * 0x18);
        if (entry->active) {
            return entry;
        }
    }
    return 0;
}
