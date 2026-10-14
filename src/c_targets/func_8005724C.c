/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_80084B38;
extern s32 D_8008B6C8;
extern void func_8005C2B0(s32);

void func_8005724C(void)
{
    if (--D_80084B38 == 0) {
        func_8005C2B0(D_8008B6C8);
    }
}
