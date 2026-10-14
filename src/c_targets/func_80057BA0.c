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
extern volatile s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 D_8008D8D0[];

/* Queue a command id; flag an overflow when the queue is full. */
void func_80057BA0(s32 cmd)
{
    if (D_80084B80 == 0) {
        if (D_80084B7C < 0x200) {
            D_8008D8D0[D_80084B7C++] = cmd;
            return;
        }
        D_80084B80 = 1;
    }
}
