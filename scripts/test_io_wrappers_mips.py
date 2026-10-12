#!/usr/bin/env python3
"""ROM/C I/O-wrapper ABI comparison; SDK calls are doubles, not hardware I/O."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
DEVICE, RECORDS, RESULTS, COUNT, FILE, RECORD, NAMES_BUFFER = range(0x80300000, 0x80307000, 0x1000)
STACK, STOP = 0x807FF000, 0x80700000
CALLS = {0x8005FBA0:6, 0x8005EAB0:7, 0x80061EF0:3, 0x800626A0:3,
         0x8005E710:3, 0x8005EA50:1, 0x8005E460:1, 0x800623F0:3,
         0x8005E4E0:1, 0x8005E500:1, 0x8005F0A0:5, 0x8005F960:3,
         0x8005FD30:2, 0x8005FE40:3, 0x800605D0:3, 0x8005FFF0:1, 0x8005F540:6,
         0x800602B0:1,0x800440E8:2}
GROUPS = ((0x8004D5C0,0x8004D5F0,()), (0x8004D5F0,0x8004D65C,()),
          (0x8004D65C,0x8004D700,(0x8004D694,)), (0x8004D700,0x8004D75C,(0x8004D728,)),
          (0x8004D75C,0x8004D7CC,()), (0x8004D7CC,0x8004D85C,()), (0x8004D85C,0x8004D88C,()),
          (0x8004D88C,0x8004D8BC,()), (0x8004D8BC,0x8004D8DC,()),
          (0x8004D8DC,0x8004D910,()), (0x8004DB48,0x8004DB7C,()),
          (0x8004DB7C,0x8004DC50,()))


def phys(a): return a & 0x1FFFFFFF
def word(mu,a,v): mu.mem_write(phys(a),struct.pack(">I",v & 0xFFFFFFFF))
def read(mu,a): return struct.unpack(">I",mu.mem_read(phys(a),4))[0]


def execute(base, entry, code, seed):
    mu=Uc(UC_ARCH_MIPS,UC_MODE_MIPS32|UC_MODE_BIG_ENDIAN)
    mu.mem_map(0,0x800000); mu.mem_write(phys(base),code)
    mu.mem_write(phys(RECORDS),b"\xa5"*512)
    word(mu,FILE,0x87654321); word(mu,RECORD+4,0xAABBCCDD)
    mu.mem_write(phys(RECORD+8),bytes.fromhex("f123"))
    for i in range(4):
        word(mu,0x800839CC+i*4,seed&3); word(mu,0x800827F4+i*4,0xA5A5A5A5)
        mu.mem_write(phys(0x80102250+i*2),bytes.fromhex("007b"))
    args={0x8004D5C0:[DEVICE,0xFFFF0000+seed,0xAABBCCDD,NAMES_BUFFER,NAMES_BUFFER+16,COUNT],
          0x8004D65C:[DEVICE,0xFFFF0000+seed,0xAABBCCDD,NAMES_BUFFER,NAMES_BUFFER+16,COUNT],
          0x8004D694:[seed%4],0x8004D75C:[seed%4],0x8004D728:[DEVICE,RECORD],
          0x8004D7CC:[DEVICE,RECORDS,RESULTS,COUNT],0x8004D85C:[DEVICE,seed],
          0x8004D88C:[DEVICE,seed],0x8004D8BC:[DEVICE],
          0x8004D8DC:[DEVICE,FILE,RECORDS],0x8004DB48:[DEVICE,FILE,RECORDS],
          0x8004DB7C:[seed%4]}.get(entry,[])
    for i,a in enumerate(args):
        if i<4: mu.reg_write(getattr(r,f"UC_MIPS_REG_{4+i}"),a)
        else: word(mu,STACK+16+(i-4)*4,a)
    mu.reg_write(r.UC_MIPS_REG_SP,STACK); mu.reg_write(r.UC_MIPS_REG_RA,STOP)
    saved={getattr(r,f"UC_MIPS_REG_{i}"):0x13570000+i for i in (*range(16,24),28,30)}
    for reg,v in saved.items(): mu.reg_write(reg,v)
    events=[]
    def hook(uc,address,size,user):
        if address not in CALLS: return
        sp=uc.reg_read(r.UC_MIPS_REG_SP)
        a=[uc.reg_read(getattr(r,f"UC_MIPS_REG_{4+i}")) if i<4 else read(uc,sp+16+(i-4)*4)
           for i in range(CALLS[address])]
        events.append([address,a]); result=(seed%3)-1
        if address in (0x8005FBA0,0x8005EAB0): word(uc,a[-1],37)
        elif address==0x8005E4E0:
            for i in range(4): uc.mem_write(phys(a[0]+i*4+2),bytes([seed,seed]))
        elif address==0x8005F960:
            uc.mem_write(phys(a[2]),bytes([a[1]])*32); result+=a[1]
        elif address==0x8005FD30: word(uc,a[1],123)
        pc=uc.reg_read(r.UC_MIPS_REG_RA)
        for i in (1,*range(2,16),24,25): uc.reg_write(getattr(r,f"UC_MIPS_REG_{i}"),0xDEAD0000+i)
        uc.reg_write(r.UC_MIPS_REG_V0,result & 0xFFFFFFFF); uc.reg_write(r.UC_MIPS_REG_PC,pc)
    mu.hook_add(UC_HOOK_CODE,hook)
    mu.emu_start(entry,STOP,timeout=1000000,count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC)==STOP and mu.reg_read(r.UC_MIPS_REG_SP)==STACK
    assert all(mu.reg_read(k)==v for k,v in saved.items())
    return {"events":events,"return":None if entry in (0x8004D5F0,0x8004D7CC,0x8004DB7C) else mu.reg_read(r.UC_MIPS_REG_V0),
            "records":bytes(mu.mem_read(phys(RECORDS),512)).hex(),
            "results":bytes(mu.mem_read(phys(RESULTS),64)).hex(),"count":read(mu,COUNT),
            "motor_flags":bytes(mu.mem_read(phys(0x800827F4),16)).hex(),
            "motor_sentinels":bytes(mu.mem_read(phys(0x80102250),8)).hex()}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates",type=Path,required=True)
    parser.add_argument("--sources",type=Path,default=ROOT/"src/c_targets")
    parser.add_argument("--report",type=Path,required=True)
    args=parser.parse_args(); rom=(ROOT/"baseroms/offroad.us.z64").read_bytes(); reports=[]
    for base,end,embedded in GROUPS:
        name=f"func_{base:08X}"; folder=args.candidates/name
        source=(args.sources/(name+".c")).read_bytes()
        assert source==(folder/"source.c").read_bytes(),f"stale source: {name}"
        code=(folder/"candidate.full.bin").read_bytes(); original=rom[phys(base)+0xC00:phys(end)+0xC00]
        failures=[]
        for entry in (base,*embedded):
            for seed in range(256):
                expected=execute(base,entry,original,seed); actual=execute(base,entry,code,seed)
                if expected!=actual: failures.append({"entry":hex(entry),"seed":seed,"rom":expected,"candidate":actual})
        reports.append({"range":name,"cases":256*(1+len(embedded)),"mismatches":failures,
                        "source_sha256":hashlib.sha256(source).hexdigest(),"candidate_sha256":hashlib.sha256(code).hexdigest()})
        print(f"{name}: {reports[-1]['cases']} MIPS cases, {len(failures)} mismatches",flush=True)
    # A changed fixed transfer size must be visible in the SDK-call transcript.
    folder=args.candidates/"func_8004D8DC"; code=(folder/"candidate.full.bin").read_bytes()
    needle=bytes.fromhex("24020800"); assert code.count(needle)==1
    assert execute(0x8004D8DC,0x8004D8DC,code,0)!=execute(0x8004D8DC,0x8004D8DC,code.replace(needle,bytes.fromhex("24020400")),0)
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps({"results":reports,"negative_control_detected":True,
        "rom_sha256":hashlib.sha256(rom).hexdigest(),
        "scope":"MIPS32 ABI and memory comparison with SDK doubles; not physical controllers, peripherals, or SDK execution."},indent=2)+"\n")
    raise SystemExit(any(x["mismatches"] for x in reports))


if __name__=="__main__": main()
