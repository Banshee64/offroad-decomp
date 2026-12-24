#!/usr/bin/env python3
"""Check the recovered atomic libaudio player-list insertion."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005CAB0")

HARNESS = r'''#include "FUNC_SOURCE"

static u32 calls[2];
static int call_count;

u32 func_80061DA0(u32 mask) {
    calls[call_count++] = mask;
    return 0x1234;
}

int main(void) {
    ALPlayer prior = {0};
    ALPlayer player = {0};
    ALSynth synth = {0};

    prior.samplesLeft = 900;
    synth.head = &prior;
    synth.curSamples = 456;

    func_8005CAB0(&synth, &player);
    if (call_count != 2 || calls[0] != 1 || calls[1] != 0x1234) return 1;
    if (synth.head != &player || player.next != &prior) return 2;
    return player.samplesLeft != 456;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-syn-add-player-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynAddPlayer: host semantic harness passed")


if __name__ == "__main__":
    main()
