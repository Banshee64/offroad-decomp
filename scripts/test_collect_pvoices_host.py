#!/usr/bin/env python3
"""Check the recovered libaudio lame-to-free voice-list transfer."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005C8D0")

HARNESS = r'''#include "FUNC_SOURCE"

void func_8005C32C(ALLink *link, ALLink *list) {
    link->next = list->next;
    link->prev = list;
    if (list->next) list->next->prev = link;
    list->next = link;
}

void func_8005C34C(ALLink *link) {
    if (link->next) link->next->prev = link->prev;
    if (link->prev) link->prev->next = link->next;
}

int main(void) {
    ALSynth synth = {0};
    ALLink first = {0, 0};
    ALLink second = {0, 0};

    synth.pLameList.next = &first;
    first.prev = &synth.pLameList;
    first.next = &second;
    second.prev = &first;
    func_8005C8D0(&synth);
    if (synth.pLameList.next != 0) return 1;
    if (synth.pFreeList.next != &second) return 2;
    if (second.next != &first || first.prev != &second) return 3;
    return first.next != 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-collect-pvoices-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("_collectPVoices: host semantic harness passed")


if __name__ == "__main__":
    main()
