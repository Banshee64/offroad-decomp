#!/usr/bin/env python3
"""Check selected auxiliary bus, effect wiring, and constructor call order."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include "src/c_targets/func_8005D0F0.c"

static ALAuxBus buses[3];
static ALSynConfig config;
static ALHeap heap;
static ALMainBus main_bus;
static int stage, selected;
void func_80062E74(ALFx *fx, ALSynConfig *c, ALHeap *h) {
    assert(stage++ == 0);
    assert(fx == &buses[selected].fx[0] && c == &config && h == &heap);
}
int func_80065740(void *fx, int command, void *source) {
    assert(stage++ == 1);
    assert(fx == &buses[selected].fx[0] && command == 1);
    assert(source == &buses[selected]);
    return 0;
}
int func_800650B0(void *bus, int command, void *fx) {
    assert(stage++ == 2);
    assert(bus == &main_bus && command == 2 && fx == &buses[selected].fx[0]);
    return 0;
}
int main(void) {
    ALSynth synth = {0};
    synth.mainBus = &main_bus;
    synth.auxBus = buses;
    for (selected = 0; selected < 3; ++selected) {
        stage = 0;
        assert(func_8005D0F0(&synth, selected, &config, &heap) == &buses[selected].fx[0]);
        assert(stage == 3);
    }
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory(prefix="offroad-alloc-fx-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-I", str(ROOT),
                        "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynAllocFX: constructor order and three bus selections passed")

if __name__ == "__main__":
    main()
