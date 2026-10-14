/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_8008DF34;
extern s32 D_8008DF3C;
extern s32 D_8008DF48;
extern s32 func_800573BC(s32);
extern void func_8005B570(s32);

s32 func_8005B5F8(void)
{
    if (D_8008DF3C == 0) {
        D_8008DF48 = func_800573BC(D_8008DF34);
        if (D_8008DF48 == 0) {
            func_8005B570(1);
            return 0;
        }
    }
    D_8008DF3C++;
    return 1;
}
