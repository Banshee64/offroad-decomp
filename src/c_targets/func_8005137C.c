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

extern Player *D_8008B67C;
extern s32 func_8005B5BC(void);

s32 func_8005137C(s32 index)
{
    if (index < 0 || index >= func_8005B5BC()) {
        return 0;
    }
    if (D_8008B67C->bank->slots[index].active == 0) {
        return 0;
    }
    return 1;
}
