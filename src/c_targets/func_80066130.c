#include "offroad_names.h"
void __osSpSetStatus(int value) {
    *(volatile int *)0xA4040010 = value;
}
