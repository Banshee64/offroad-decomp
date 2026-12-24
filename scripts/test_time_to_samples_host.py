#!/usr/bin/env python3
"""Check the recovered 16-sample-aligned libaudio timing conversion."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005C9AC")

HARNESS = r'''#include "FUNC_SOURCE"

double synthesizer_rodata_0010 = 1000000.0;
double synthesizer_rodata_0018 = 0.5;

int main(void) {
    ALSynth config = {0};
    config.outputRate = 44100;
    if (func_8005C9AC(&config, 1000000) != 44096) return 1;
    if (func_8005C9AC(&config, 500000) != 22048) return 2;
    config.outputRate = 48000;
    if (func_8005C9AC(&config, 334) != 16) return 3;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-time-to-samples-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("_timeToSamples: host semantic harness passed")


if __name__ == "__main__":
    main()
