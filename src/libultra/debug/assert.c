/* libultra: __assert. One retail object (assert.o in the SDK archive). */
/* module: 0x80062DC0 0x80062DD0 */
#include "offroad_os.h"

/*
 * __assert(expression, file, line) in a ROM build: does nothing.
 */
void __assert(char *expression, char *file, s32 line) {
}
