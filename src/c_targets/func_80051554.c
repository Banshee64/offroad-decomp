/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_800571E8(s32);
extern s32 D_80084A80;
extern s32 D_80084A84;

void func_80051554(void) {
    if (D_80084A80 != 0) {
        if (D_80084A84 != 0) {
            func_800571E8(D_80084A84);
            D_80084A84 = 0;
        }
        D_80084A80 = 0;
    }
}
