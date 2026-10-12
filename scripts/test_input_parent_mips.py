#!/usr/bin/env python3
"""ROM/C/oracle checks for input mapping; producer/helper/callback are doubles."""
import argparse
import copy
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
BASE, END = 0x800111EC, 0x80011748
WORDS, FLAGS, PREVIOUS, EDGES = 0x800903D0, 0x801021FC, 0x8006D000, 0x800903BC
CYCLE, STATE, ENABLED, TABLE = 0x80097120, 0x80103A68, 0x80105D98, 0x8006D06C
MODE, OPTION, OVERRIDE, CALLBACK_GATE = 0x80102210, 0x8006D008, 0x8006EC20, 0x80101B28
ROWS_A, ROWS_B = 0x80103338, 0x8010334C
STACK, STOP = 0x807FF000, 0x80700000


def phys(address):
    return address & 0x1FFFFFFF


def word(mu, address, value):
    mu.mem_write(phys(address), struct.pack(">I", value & 0xFFFFFFFF))


def read(mu, address):
    return struct.unpack(">I", mu.mem_read(phys(address), 4))[0]


def oracle(case):
    state = copy.deepcopy(case)
    state["flags"] = [0, 0]
    state["edges"] = [0, 0]
    events = [[0x8004D910, [WORDS + 4]]]
    selected = ROWS_A if state["mode"] == 3 and state["option"] & 1 and not state["override"] else ROWS_B
    rows = state["rows_a"] if selected == ROWS_A else state["rows_b"]
    for i in range(2):
        events.append([0x80011748, [WORDS, i, selected]])
        state["flags"][i] |= state["helper_flags"][i]
        if state["mutation"] == 1:
            state["words"][i] ^= 0x1800
        bits = state["words"][i]
        row = rows[i * 10:i * 10 + 10]
        active = [bool(bits & (1 << (b & 31))) for b in row]
        state["action_a"][i] = 0x3F800000 if active[2] else 0
        state["action_b"][i] = 0x3F800000 if active[3] else 0
        if active[2]: state["flags"][i] |= 0x20
        if active[3]: state["flags"][i] |= 0x10000
        if active[4]: state["flags"][i] |= 0x08000000
        elif active[5]: state["flags"][i] |= 0x10000000
        if active[7]:
            if not state["previous"][i] & 0x700000:
                state["cycle"][i] = {0x100000: 0x200000, 0x200000: 0x400000}.get(state["cycle"][i], 0x100000)
            state["flags"][i] |= state["cycle"][i]
        if bits & 0x800: state["flags"][i] |= 4
        for column, flag in ((6, 0x40000000), (8, 0x20000), (9, 0x20000000)):
            if active[column]: state["flags"][i] |= flag
        state["edges"][i] = state["flags"][i] & (~state["previous"][i] & 0xFFFFFFFF)
        state["previous"][i] = state["flags"][i]
        if not state["override"]:
            if state["edges"][i] & 0x40000000 and state["mode"] == 3 and state["option"] & 1 and state["callback_gate"]:
                events.append([0x80019EF0, [i]])
                if state["mutation"] == 2:
                    state["enabled"][i] = 0
                elif state["mutation"] == 3:
                    state["selection"][i] = 3
                    state["edges"][i] = 0x10000000
                    state["flags"][i] ^= 0x100
                    state["override"] = 1
            if not state["enabled"][i]: continue
            if state["edges"][i] & 0x08000000:
                if state["selection"][i] < 4: state["selection"][i] += 1
            elif state["edges"][i] & 0x10000000:
                if state["selection"][i] >= 2: state["selection"][i] -= 1
            elif state["selection"][i] == 0:
                state["selection"][i] = 1
        if state["enabled"][i] and state["selection"][i] >= 0:
            state["flags"][i] |= state["table"][state["selection"][i]]
    return state, events


def execute(code, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    # Oversized drafts can overlap the helper's original address. Move only
    # its jal target to a test-double trampoline, leaving the parent body intact.
    original_call = struct.pack(">I", 0x0C000000 | ((0x80011748 >> 2) & 0x03FFFFFF))
    assert code.count(original_call) == 1
    trampoline_call = struct.pack(">I", 0x0C000000 | ((0x80710000 >> 2) & 0x03FFFFFF))
    mu.mem_write(phys(BASE), code.replace(original_call, trampoline_call))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    arrays = {WORDS: "words", FLAGS: "flags", PREVIOUS: "previous", EDGES: "edges",
              CYCLE: "cycle", ENABLED: "enabled", TABLE: "table"}
    guards = []
    for address, key in arrays.items():
        # FLAGS-4 and PREVIOUS+8 are real globals, not generic guards.
        for i, value in enumerate(case[key]): word(mu, address + i * 4, value)
    for address, key in ((MODE, "mode"), (OPTION, "option"), (OVERRIDE, "override"), (CALLBACK_GATE, "callback_gate")):
        word(mu, address, case[key])
    for i in range(2):
        for offset, key in ((0, "axis"), (4, "action_a"), (8, "action_b"), (12, "selection")):
            word(mu, STATE + i * 16 + offset, case[key][i])
    for address, key in ((ROWS_A, "rows_a"), (ROWS_B, "rows_b")):
        mu.mem_write(phys(address), bytes(case[key]))
    for address in (WORDS - 4, WORDS + 8, STATE - 4, STATE + 32, ENABLED - 4, ENABLED + 8):
        word(mu, address, 0xA5A55A5A)
        guards.append(address)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000+i for i in (*range(16, 24), 28, 30)}
    for register, value in saved.items(): mu.reg_write(register, value)
    events = []

    def hook(uc, address, size, user):
        if address == 0x80710000: address = 0x80011748
        elif address not in (0x8004D910, 0x80019EF0): return
        argc = 3 if address == 0x80011748 else 1
        args = [uc.reg_read(getattr(r, f"UC_MIPS_REG_{4+i}")) for i in range(argc)]
        events.append([address, args])
        result = 0
        if address == 0x8004D910:
            word(uc, args[0], case["words"][1])
            result = case["words"][0]
        elif address == 0x80011748:
            i = args[1]
            word(uc, FLAGS + i*4, read(uc, FLAGS + i*4) | case["helper_flags"][i])
            if case["mutation"] == 1: word(uc, WORDS + i*4, read(uc, WORDS+i*4) ^ 0x1800)
        else:
            i = args[0]
            if case["mutation"] == 2: word(uc, ENABLED+i*4, 0)
            elif case["mutation"] == 3:
                word(uc, STATE+i*16+12, 3)
                word(uc, EDGES+i*4, 0x10000000)
                word(uc, FLAGS+i*4, read(uc, FLAGS+i*4) ^ 0x100)
                word(uc, OVERRIDE, 1)
        resume = uc.reg_read(r.UC_MIPS_REG_RA)
        for i in (1, *range(2, 16), 24, 25): uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000+i)
        uc.reg_write(r.UC_MIPS_REG_V0, result)
        uc.reg_write(r.UC_MIPS_REG_PC, resume)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(BASE, STOP, timeout=1000000, count=20000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP and mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(k) == v for k, v in saved.items())
    assert all(read(mu, a) == 0xA5A55A5A for a in guards)
    actual = {key: [read(mu, address+i*4) for i in range(len(case[key]))] for address, key in arrays.items()}
    for offset, key in ((0, "axis"), (4, "action_a"), (8, "action_b"), (12, "selection")):
        actual[key] = [read(mu, STATE+i*16+offset) for i in range(2)]
    actual["selection"] = [x if x < 0x80000000 else x-0x100000000 for x in actual["selection"]]
    for address, key in ((MODE, "mode"), (OPTION, "option"), (OVERRIDE, "override"), (CALLBACK_GATE, "callback_gate")):
        actual[key] = read(mu, address)
    for address, key in ((ROWS_A, "rows_a"), (ROWS_B, "rows_b")):
        actual[key] = list(mu.mem_read(phys(address), 20))
    return actual, events


def cases():
    rng = random.Random(0x111EC)
    for seed in range(4096):
        case = {"words": [seed & 1023, rng.getrandbits(32)], "flags": [0xA5A5A5A5]*2,
                "previous": [0, 0] if seed % 3 else [rng.getrandbits(32) for _ in range(2)],
                "edges": [0xFFFFFFFF]*2, "cycle": [rng.choice((0, 0x100000, 0x200000, 0x400000, 0xFFFFFFFF)) for _ in range(2)],
                "enabled": [seed % 2, (seed // 2) % 2], "selection": [rng.randrange(-2, 8) for _ in range(2)],
                "table": [rng.getrandbits(32) for _ in range(16)], "axis": [0x3F000000, 0xBF800000],
                "action_a": [0xDEADBEEF]*2, "action_b": [0xDEADBEEF]*2,
                "mode": 3 if seed % 3 else 2, "option": (seed // 2) % 4,
                "override": (seed // 4) % 2, "callback_gate": (seed // 8) % 2,
                "rows_a": list(range(10))*2, "rows_b": list(reversed(range(10)))*2,
                "helper_flags": [0, 0] if seed < 2048 else [rng.getrandbits(32) for _ in range(2)],
                "mutation": seed % 4}
        if seed >= 3072:
            case["rows_a"] = list(rng.randbytes(20))
            case["rows_b"] = list(rng.randbytes(20))
            case["words"][0] = rng.getrandbits(32)
        yield case


def scenarios():
    initial = list(cases())
    for case in initial:
        yield "single", case
    # Feed the oracle's post-update state into repeated updates, including held
    # buttons and release/repress transitions. Both executable versions must
    # agree at every step before that state is used by the following step.
    for seed, case in enumerate(initial[:512]):
        case = copy.deepcopy(case)
        case["enabled"] = [1, 1]
        case["override"] = 0
        case["mutation"] = seed % 4
        held = case["words"][:]
        for phase in range(3):
            case["words"] = [0, 0] if phase == 1 and seed % 2 else held[:]
            yield "sequence", case
            case, _ = oracle(case)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--source", type=Path, default=ROOT/"src/nonmatching/input/func_800111EC.c")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    source = args.source.read_bytes()
    assert source == (args.candidate.parent/"source.c").read_bytes(), "stale compiler snapshot"
    rom = (ROOT/"baseroms/offroad.us.z64").read_bytes()
    original = rom[phys(BASE)+0xC00:phys(END)+0xC00]
    compiled = args.candidate.read_bytes()
    callback_cases = 0
    counts = {"single": 0, "sequence": 0}
    for seed, (kind, case) in enumerate(scenarios()):
        expected, events = oracle(case)
        for label, code in (("ROM", original), ("C", compiled)):
            actual, calls = execute(code, case)
            assert calls == events, (label, seed, calls, events)
            for key, value in actual.items(): assert value == expected[key], (label, seed, key, value, expected[key])
        callback_cases += int(any(event[0] == 0x80019EF0 for event in events))
        counts[kind] += 1
        if (seed+1) % 1024 == 0: print(f"{seed+1} parent comparisons passed", flush=True)
    # Mutating the mapped action flag must change the observable result.
    needle = bytes.fromhex("34420020")
    assert original.count(needle) == 1
    mutation = original.replace(needle, bytes.fromhex("34420040"))
    detected = any(execute(original, c) != execute(mutation, c) for c in list(cases())[:64])
    assert detected and callback_cases
    report = {"cases": seed+1, "case_groups": counts, "mismatches": 0, "callback_cases": callback_cases,
              "negative_control_detected": detected, "source_sha256": hashlib.sha256(source).hexdigest(),
              "candidate_sha256": hashlib.sha256(compiled).hexdigest(), "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "rom_bytes": len(original), "candidate_bytes": len(compiled),
              "scope": "ROM/C/independent oracle, ABI and final memory; producer, axis helper and callback doubles, not hardware or full game execution."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__": main()
