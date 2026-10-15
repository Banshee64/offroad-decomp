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
    u8 unk0[0xC];
    s32 active;
} Slot;

typedef struct {
    u8 unk0[0x20];
    Slot *slots;
} Bank;

typedef struct {
    u8 unk0[0xC];
    Bank *bank;
} Player;

extern Player *D_8008DF30;
extern s32 D_8008DF50;
extern s32 func_8005B5CC(void);
extern s32 func_8005B5F8(void);
extern void func_8005B668(void);
extern s32 func_8005BD78(s32);
extern s32 func_8005BE34(s32, s32);

/* Mark a slot unloaded; returns 1 if it was loaded. */
s32 func_8005BEC0(s32 index)
{
    s32 result = 0;

    if (D_8008DF50 != 0) {
        Slot *slot;

        if (func_8005B5CC() == 0) {
            return 0;
        }
        slot = &D_8008DF30->bank->slots[index];
        if (slot->active != 0) {
            slot->active = 0;
            result = 1;
        }
    }
    return result;
}

/* Total size of a -1 terminated list of slots. */
s32 func_8005BF40(s16 *list)
{
    s32 total = 0;
    s16 *p;

    if (D_8008DF50 != 0) {
        if (list[0] != -1) {
            p = list;
            do {
                total += func_8005BD78(*p);
            } while (*++p != -1);
        }
    }
    return total;
}

s32 func_8005BFB8(s16 *list, s32 base)
{
    s32 total = 0;
    s16 *p;

    if (D_8008DF50 != 0) {
        if (func_8005B5F8() == 0) {
            return 0;
        }
        if (list[0] != -1) {
            p = list;
            do {
                total += func_8005BE34(*p, base + total);
            } while (*++p != -1);
        }
        func_8005B668();
    }
    return total;
}

s32 func_8005C064(s16 *list)
{
    s16 *p;
    s32 result = 0;

    if (D_8008DF50 != 0) {
        if (list[0] != -1) {
            p = list;
            do {
                func_8005BEC0(*p);
                result = 1;
            } while (*++p != -1);
        }
    }
    return result;
}
