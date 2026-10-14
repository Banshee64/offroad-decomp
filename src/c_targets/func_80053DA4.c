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
    u32 b31 : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 rest : 28;
    u8 unk4[0x14];
} Entry;

typedef struct {
    u8 unk0[4];
    u8 count;
    u8 unk5[0x13];
    Entry *entries;
} Player;

extern u32 D_80084B04;
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern void func_80053E7C(s32);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80057BA0(s32);
extern void func_80057BF8(void *, s32);
extern void func_80057CA4(void *, s32);

void func_80053DA4(s32 arg0)
{
    s32 count;
    Entry *entry;
    u32 n;

    if (func_80051358() != 0) {
        func_8005720C();
        count = D_8008B67C->count;
        entry = D_8008B67C->entries;
        n = D_80084B04;
        if (count != 0) {
            while (n--) {
                if (entry->b31) {
                    entry->b28 = 1;
                    if (--count == 0) {
                        break;
                    }
                }
                entry++;
            }
        }
        func_80057BA0(9);
        func_80057BF8(&arg0, 4);
        func_8005724C();
    }
}

void func_80053E4C(void)
{
    s32 a;

    func_80057CA4(&a, 4);
    func_80053E7C(a);
}
