#!/usr/bin/env python3
"""Check the recovered libaudio lame-to-free voice-list transfer."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005C8D0.c"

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
    AudioLink first = {0, 0};
    AudioLink second = {0, 0};

    synth.lame_list.next = &first;
    first.prev = &synth.lame_list;
    first.next = &second;
    second.prev = &first;
    func_8005C8D0(&synth);
    if (synth.lame_list.next != 0) return 1;
    if (synth.free_list.next != &second) return 2;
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
