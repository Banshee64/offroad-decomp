extern char D_80087F0C;
extern char D_80087F10;
extern int func_80069150(void);
extern void func_80062DC0(void *file, void *line, int error);
int func_80066390(unsigned int address, unsigned int *value) {
    if (address & 3) func_80062DC0(&D_80087F0C, &D_80087F10, 0x33);
    if (value == 0) func_80062DC0(&D_80087F0C, &D_80087F10, 0x34);
    if (func_80069150()) return -1;
    *value = *(volatile unsigned int *)(0xA0000000 | address);
    return 0;
}
