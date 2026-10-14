/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
#define FIELD(expr, type, offset) (*(type)((u8 *)(expr) + (offset)))
extern s32 func_80051554();
extern s32 func_80052B18();
extern s32 func_800571F0();
extern s32 D_80084A78;
extern void *D_80084AC0;
extern void *D_80084AC4;
extern s32 D_8008B67C;

void func_800515A4(void) {
    if (D_80084A78 != 0) {
        func_80052B18();
        func_800571F0();
        FIELD(D_80084AC0, s32 (**)(s32), 4)(D_8008B67C);
        FIELD(D_80084AC4, s32 (**)(s32), 4)(D_8008B67C);
        func_80051554();
        D_80084A78 = 0;
    }
}
