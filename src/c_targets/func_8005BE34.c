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
extern s32 func_8005B6BC(s32, s32);

s32 func_8005BE34(s32 index, s32 arg1)
{
    s32 result = 0;

    if (D_8008DF50 != 0) {
        if (func_8005B5CC() == 0) {
            return 0;
        }
        if (D_8008DF30->bank->slots[index].active == 0) {
            result = func_8005B6BC(index, arg1);
        }
    }
    return result;
}
