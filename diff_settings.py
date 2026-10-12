"""asm-differ settings for prepared, relocated single-function candidates."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def add_custom_arguments(parser):
    parser.add_argument("--offroad-target", required=True,
                        help="Function prepared by scripts/asm_diff.py")


def apply(config, args):
    directory = ROOT / "build/asm-differ" / args.offroad_target
    metadata = json.loads((directory / "metadata.json").read_text())
    config.update(
        arch="mips", baseimg=str(directory / "reference.bin"),
        myimg=str(directory / "current.bin"),
        objdump_executable="mips64-elf-objdump",
        objdump_flags=[f"--adjust-vma={metadata['ram_start']}"],
        source_directories=[str(ROOT / "src"), str(ROOT / "include")],
    )
