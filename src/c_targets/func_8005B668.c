/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_8008DF3C;
extern s32 D_8008DF48;
extern void func_8005746C(s32);

void func_8005B668(void)
{
    if (D_8008DF3C == 1) {
        func_8005746C(D_8008DF48);
    }
    if (D_8008DF3C > 0) {
        D_8008DF3C--;
    }
}
