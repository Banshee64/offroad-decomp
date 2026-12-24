#!/usr/bin/env python3
"""Check the recovered libaudio allocated-to-lame voice transition."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005C924")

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
    PVoice voice = {{0, &synth.pAllocList}};

    synth.pAllocList.next = &voice.node;
    func_8005C924(&synth, &voice);
    if (synth.pAllocList.next != 0) return 1;
    if (synth.pLameList.next != &voice.node) return 2;
    return voice.node.prev != &synth.pLameList;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-free-pvoice-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("_freePVoice: host semantic harness passed")


if __name__ == "__main__":
    main()
