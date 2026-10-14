/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_80051414();
extern s32 func_800571CC();
extern s32 func_800571F0();
extern s32 D_80084A74;
extern s32 D_80084B24;

s32 func_80051454(void) {
    s32 var_v1;

    var_v1 = 0;
    if (D_80084A74 == 0) {
        func_800571F0();
        if (D_80084B24 == 0) {
            func_80051414();
        }
        func_800571CC();
        D_80084A74 = 1;
        var_v1 = 1;
    }
    return var_v1;
}
