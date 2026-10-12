#!/usr/bin/env python3
"""Check the recovered libaudio allocated-to-lame voice transition."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005C924.c"

HARNESS = r'''#include "FUNC_SOURCE"

void func_8005C32C(AudioLink *link, AudioLink *list) {
    link->next = list->next;
    link->prev = list;
    if (list->next) list->next->prev = link;
    list->next = link;
}

void func_8005C34C(AudioLink *link) {
    if (link->next) link->next->prev = link->prev;
    if (link->prev) link->prev->next = link->next;
}

int main(void) {
    AudioSynthVoiceLists synth = {{0}, {0, 0}, {0, 0}, {0, 0}};
    AudioLink voice = {0, &synth.allocated_list};

    synth.allocated_list.next = &voice;
    func_8005C924(&synth, &voice);
    if (synth.allocated_list.next != 0) return 1;
    if (synth.lame_list.next != &voice) return 2;
    return voice.prev != &synth.lame_list;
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
