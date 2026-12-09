/* kmc-flags: -g */
#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* 9999900000000.0f: ROM bits 0x55118488 (neither infinity nor 1e13f). */
float FloatRecipSafe(float value) {
    return value != 0.0f ? 1.0f / value : 9999900000000.0f;
}
