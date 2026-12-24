#!/usr/bin/env python3
"""Check SP readiness polling and halted-only program-counter writes."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8005DA8C.c"
#include "src/c_targets/func_80066140.c"

volatile u32 test_sp_status, test_sp_pc;
static int polls, busy_polls, writes;
int func_80066100(void) {
    return polls++ < busy_polls;
}
void func_80066130(unsigned int status) {
    assert(polls == busy_polls + 1 && status == 0x125);
    ++writes;
}
int main(void) {
    unsigned int status;
    for (busy_polls = 0; busy_polls < 5; ++busy_polls) {
        polls = writes = 0;
        func_8005DA8C(0);
        assert(polls == busy_polls + 1 && writes == 1);
    }
    for (status = 0; status < 16; ++status) {
        test_sp_status = status;
        test_sp_pc = 0x1234;
        assert(func_80066140(0x1000) == ((status & 1) ? 0 : -1));
        assert(test_sp_pc == ((status & 1) ? 0x1000 : 0x1234));
        assert(test_sp_status == status);
    }
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory(prefix="offroad-sp-control-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("SP task control: polling order and halted/running cases passed")

if __name__ == "__main__":
    main()
