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

extern void func_800536A8(s32, s32);

void func_800535A0(s32 key, s32 arg1)
{
    s32 count;
    Entry *entry;
    u32 n;

    if (func_8005137C(key) != 0) {
        func_8005720C();
        count = D_8008B67C->count;
        entry = D_8008B67C->entries;
        n = D_80084B04;
        if (count != 0) {
            while (n--) {
                if (entry->active) {
                    count--;
                    if (key == entry->id) {
                        entry->b29 = 1;
                    }
                    if (count == 0) {
                        break;
                    }
                }
                entry++;
            }
        }
        func_80057BA0(6);
        func_80057BF8(&key, 4);
        func_80057BF8(&arg1, 4);
        func_8005724C();
    }
}

void func_80053668(void)
{
    s32 a;
    s32 b;

    func_80057CA4(&a, 4);
    func_80057CA4(&b, 4);
    func_800536A8(a, b);
}
