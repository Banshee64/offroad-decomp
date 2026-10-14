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
    u16 count;
    s32 offset;
    u8 unk8[4];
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
extern u32 D_80084B18;
extern s32 func_8005B5CC(void);

s32 func_8005BD78(s32 index)
{
    Slot *slot;
    s32 result = 0;

    if (D_8008DF50 != 0) {
        if (func_8005B5CC() == 0) {
            return 0;
        }
        slot = &D_8008DF30->bank->slots[index];
        if (D_80084B18 < slot->count) {
            return 0;
        }
        if (slot->active == 0) {
            s32 size = slot->count * 12;

            size += size & 1;
            size += size & 2;
            size += size & 4;
            result = slot->offset + size;
        }
    }
    return result;
}
