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
extern s32 func_8005C290(s32 *);
extern void func_8005C2B0(s32);

void func_8005720C(void)
{
    s32 old = D_80084B38;
    D_80084B38 = old + 1;
    if (old == 0) {
        D_8008B6C8 = func_8005C290(&D_80084B38);
    }
}
