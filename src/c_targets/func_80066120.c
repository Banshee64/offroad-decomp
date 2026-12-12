#include "offroad_names.h"
int __osSpGetStatus(void) {
    return *(volatile int *)0xA4040010;
}
