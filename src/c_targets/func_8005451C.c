/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;
typedef float f32;
typedef struct {
    u32 active : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 b27 : 1;
    u32 rest : 3;
    u8 state;
    s16 id;
    u8 unk4[4];
    s32 handle;
    u8 unkC[0xC];
} Entry;

typedef struct {
    u8 unk0[4];
    u8 count;
    u8 unk5[0x13];
    Entry *entries;
} Player;

extern u32 D_80084B04;
extern u8 D_80084B07;
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern s32 func_8005137C(s32);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80057BA0(s32);
extern void func_80057BF8(void *, s32);
extern void func_80057CA4(void *, s32);


s32 func_8005451C(s32 handle)
{
    s32 pad[2];
    s32 result;
    u8 i;
    u8 count;
    Entry *entry;

    if (func_80051358() == 0) {
        return 1;
    }
    result = 1;
    func_8005720C();
    i = D_80084B07;
    count = D_8008B67C->count;
    entry = D_8008B67C->entries;
    if (count != 0) {
        while (i--) {
            if (entry->active) {
                if (handle == entry->handle) {
                    if (entry->state == 0) {
                        result = 2;
                    } else if (entry->state == 1) {
                        result = 3;
                    }
                }
                if (--count == 0) {
                    break;
                }
            }
            entry++;
        }
    }
    func_8005724C();
    return result;
}
