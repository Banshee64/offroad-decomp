/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 func_80051334();
extern s32 func_80051434();
extern s32 func_800515A4();
extern s32 func_800571D4();
extern s32 D_80084A74;
extern s32 D_80084A78;
extern s32 D_80084B24;

void func_800514B8(s32 arg0) {
    if (func_80051334() != 0) {
        if (D_80084A74 != 0) {
            if (D_80084A78 != 0) {
                func_800515A4();
            }
            func_800571D4();
            D_80084A74 = 0;
            if ((arg0 | D_80084B24) != 0) {
                func_80051434();
            }
        }
    }
}
