#!/usr/bin/env python3
"""Check the recovered physical-voice allocator's lame-list preference."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005CCC8.c"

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
    AudioPhysicalVoice lame = {{0, 0}, 0, {0}, 0};
    AudioPhysicalVoice free_voice = {{0, 0}, 0, {0}, 0};
    AudioPhysicalVoice *selected = 0;

    synth.lame_list.next = &lame.link;
    lame.link.prev = &synth.lame_list;
    synth.free_list.next = &free_voice.link;
    free_voice.link.prev = &synth.free_list;
    if (func_8005CCC8(&synth, &selected, 3) != 0) return 1;
    if (selected != &lame || synth.lame_list.next != 0) return 2;
    return synth.allocated_list.next != &lame.link;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-allocate-pvoice-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("_allocatePVoice: host semantic harness passed")


if __name__ == "__main__":
    main()
