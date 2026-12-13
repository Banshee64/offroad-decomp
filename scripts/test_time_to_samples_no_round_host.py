#!/usr/bin/env python3
"""Check the recovered libaudio microsecond-to-sample conversion."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005C964.c"

HARNESS = r'''#include "FUNC_SOURCE"

double D_80087C20 = 1000000.0;
double D_80087C28 = 0.5;

int main(void) {
    ALSynth config = {0};
    config.outputRate = 44100;
    if (func_8005C964(&config, 1000000) != 44100) return 1;
    if (func_8005C964(&config, 500000) != 22050) return 2;
    config.outputRate = 48000;
    if (func_8005C964(&config, 10) != 0) return 3;
    if (func_8005C964(&config, 11) != 1) return 4;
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
    print("_timeToSamplesNoRound: host semantic harness passed")


if __name__ == "__main__":
    main()
