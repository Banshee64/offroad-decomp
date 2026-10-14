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
extern s32 func_8005221C(s32, s32, s32, s32, s32);
extern void *D_8008B67C;

void func_80054058(s32 arg0, s32 arg1, s32 arg2) {
    func_8005221C(FIELD(FIELD(D_8008B67C, void **, 0xC), s32 *, 0x20) + (arg0 * 0x10), arg0, arg1, 0, arg2);
}
