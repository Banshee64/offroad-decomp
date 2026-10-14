/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef struct {
    s32 hdr[2];
    s32 dramAddr;
    s32 devAddr;
    s32 size;
    s32 piHandle;
} IoMesg;

extern s32 D_80084A64;
extern s32 D_8008B5B8;
extern void func_80061BD0(s32, s32);
extern s32 func_800613C0(IoMesg *, s32, s32, s32, s32, s32, s32 *);
extern s32 func_800623F0(s32 *, s32 *, s32);

s32 func_800501D4(s32 devAddr, s32 dramAddr, s32 size)
{
    IoMesg io;
    s32 msg;

    if (D_80084A64 == 0) {
        return 0;
    }
    if (size == 0) {
        return 0;
    }
    func_80061BD0(dramAddr, size);
    func_800613C0(&io, 1, 0, devAddr, dramAddr, size, &D_8008B5B8);
    func_800623F0(&D_8008B5B8, &msg, 1);
    return size;
}
