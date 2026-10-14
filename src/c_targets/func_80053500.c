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
} Flags;

typedef struct {
    u8 unk0;
    u8 unk1;
    u8 unk2[3];
    u8 count;
} Owner;

void func_80053500(Flags *flags, Owner *owner)
{
    if (flags->b28) {
        flags->b30 = 0;
        flags->b28 = 0;
        if (++owner->count != 0) {
            owner->unk1 = 1;
        }
    }
}
