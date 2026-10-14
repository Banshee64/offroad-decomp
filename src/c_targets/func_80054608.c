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
    u8 unk1;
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

extern u8 D_80084B07;
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80057BA0(s32);
extern void func_80057BF8(void *, s32);

void func_80054608(s32 key, s32 on, s32 arg2)
{
    u8 count;
    Entry *entry;
    u8 i;

    if (func_80051358() != 0) {
        func_8005720C();
        count = D_8008B67C->count;
        entry = D_8008B67C->entries;
        i = D_80084B07;
        if (count != 0) {
            while (i--) {
                if (entry->active) {
                    if (key == entry->handle) {
                        entry->b27 = 1;
                        entry->b29 = 0;
                        entry->b28 = 0;
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                entry++;
            }
        }
        if (on) {
            func_80057BA0(0xE);
            func_80057BF8(&arg2, 4);
        } else {
            func_80057BA0(0xA);
        }
        func_80057BF8(&key, 4);
        func_8005724C();
    }
}
