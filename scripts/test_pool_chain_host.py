#!/usr/bin/env python3
"""Exercise the recovered fixed-record free-chain initializer on the host."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
SOURCE = function_source("func_80044410")

HARNESS = r'''#define OFFROAD_HOST_TEST
/* -m32: the records are 0xEC-byte RacerBody objects with 4-byte pointers */
#include "FUNC_SOURCE"

static unsigned char storage[16 * 0xec];
static RacerBody head;
RacerBody *D_8007F844;
RacerBody *D_8007F854;

static RacerBody *record_at(int index) {
    return (RacerBody *)(storage + index * 0xec);
}

int main(void) {
    int i;
    for (i = 0; i != 16; i++) {
        record_at(i)->next = (SceneObject *)1;
        record_at(i)->flags = -1;
    }
    head.next = (SceneObject *)1;
    D_8007F844 = record_at(0);
    D_8007F854 = &head;
    func_80044410();
    if (head.next != (SceneObject *)record_at(0)) return 1;
    for (i = 0; i != 15; i++) {
        if (record_at(i)->next != (SceneObject *)record_at(i + 1) || record_at(i)->flags != 0) return 2;
    }
    return record_at(15)->next != 0 || record_at(15)->flags != 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-pool-chain-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-m32", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("pool chain: host semantic harness passed")


if __name__ == "__main__":
    main()
