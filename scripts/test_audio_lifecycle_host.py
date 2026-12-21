#!/usr/bin/env python3
"""Check libaudio initialization/shutdown guards and callback ordering."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include "src/c_targets/func_8005C2D0.c"
#include "src/c_targets/func_8005C2FC.c"

ALGlobals *alGlobals; // offroad_libaudio.h type (the files include offroad_audio.h)
static int initializes, deletes;
static void *expected_object, *expected_config, *expected_global;

void func_8005C410(ALSynth *globals, ALSynConfig *config) {
    assert(globals == expected_object && config == expected_config);
    assert(alGlobals == globals);
    ++initializes;
}
void func_8005CAA0(ALSynth *globals) {
    assert(globals == expected_object && alGlobals == expected_global);
    ++deletes;
}
int main(void) {
    int first, second, config;
    func_8005C2FC(&first);
    assert(deletes == 0);

    expected_object = &first;
    expected_config = &config;
    func_8005C2D0(&first, &config);
    assert(initializes == 1 && (void *)alGlobals == &first);
    func_8005C2D0(&second, 0);
    assert(initializes == 1 && (void *)alGlobals == &first);

    /* The ROM forwards the argument, even if it differs from alGlobals. */
    expected_object = &second;
    expected_global = &first;
    func_8005C2FC(&second);
    assert(deletes == 1 && alGlobals == 0);
    func_8005C2FC(&second);
    assert(deletes == 1);

    func_8005C2D0(&second, &config);
    assert(initializes == 2 && (void *)alGlobals == &second);
    expected_global = &second;
    func_8005C2FC(&second);
    assert(deletes == 2 && alGlobals == 0);
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory(prefix="offroad-audio-lifecycle-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("audio lifecycle: guards, callback ordering, and reinitialization passed")

if __name__ == "__main__":
    main()
