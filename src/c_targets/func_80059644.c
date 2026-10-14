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
    s32 count;
    s32 flags;
    u8 items[0x200];
} PendingList;

extern PendingList *D_80084CEC;
extern PendingList D_8008DC20[];

void func_80059644(s32 flags)
{
    if ((D_80084CEC = D_8008DC20) != 0) {
        D_80084CEC->count = 0;
        D_80084CEC->flags = flags;
    }
}
