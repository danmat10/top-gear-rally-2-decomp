#!/usr/bin/env python3
"""
gen_objdiff.py — Gera objdiff.json automaticamente a partir dos arquivos em src/.

Uso:
  python3 tools/gen_objdiff.py          # Para objdiff rodando no Linux/WSL
  python3 tools/gen_objdiff.py --wsl    # Para objdiff.exe no Windows chamando `wsl make`
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC_DIR = ROOT / "src"
NONMATCHINGS_DIR = ROOT / "asm" / "nonmatchings"


def main() -> None:
    parser = argparse.ArgumentParser(description="Gera objdiff.json para o projeto.")
    parser.add_argument(
        "--wsl",
        action="store_true",
        help="Configura custom_make como `wsl make` (para rodar objdiff.exe no Windows).",
    )
    args = parser.parse_args()

    units = []
    for c_file in sorted(SRC_DIR.rglob("*.c")):
        rel = c_file.relative_to(ROOT).as_posix()       # ex.: src/ovl_menu/script_ops.c
        mod_name = c_file.relative_to(SRC_DIR).with_suffix("").as_posix()
        nonmatch_dir = NONMATCHINGS_DIR / mod_name
        has_pending = nonmatch_dir.is_dir() and any(nonmatch_dir.glob("*.s"))

        units.append(
            {
                "name": mod_name,
                "target_path": f"expected/build/{rel}.o",
                "base_path": f"build/{rel}.o",
                "metadata": {
                    "complete": not has_pending,
                    "source_path": rel,
                },
            }
        )

    config = {
        "$schema": "https://raw.githubusercontent.com/encounter/objdiff/main/config.schema.json",
        "min_version": "2.0.0",
        "custom_make": "wsl" if args.wsl else "make",
        "custom_args": ["make"] if args.wsl else [],
        "build_target": False,
        "build_base": True,
        "watch_patterns": ["src/**/*.c", "include/**/*.h"],
        "units": units,
    }

    out_path = ROOT / "objdiff.json"
    out_path.write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")
    mode = "Windows -> WSL (`wsl make`)" if args.wsl else "Linux/WSL (`make`)"
    print(f"objdiff.json gerado com {len(units)} unidade(s) [{mode}].")


if __name__ == "__main__":
    main()
