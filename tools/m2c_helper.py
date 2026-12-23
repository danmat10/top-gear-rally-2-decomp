#!/usr/bin/env python3
"""
m2c_helper.py — Roda o m2c (mips_to_c) localmente com contexto automático dos headers!

Exemplos:
  python3 tools/m2c_helper.py --func func_800A13B0
  python3 tools/m2c_helper.py --module ovl_menu/script_ops
  make m2c FUNC=func_800A13B0
  make m2c MODULE=ovl_menu/script_ops
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
M2C_SCRIPT = ROOT / "tools" / "m2c" / "m2c.py"
CTX_PATH = ROOT / "build" / "ctx.c"
INCLUDE_DIR = ROOT / "include"
NONMATCHINGS_DIR = ROOT / "asm" / "nonmatchings"


def build_context() -> Path:
    """Pré-processa os headers de include/ em build/ctx.c para o m2c conhecer suas structs."""
    CTX_PATH.parent.mkdir(parents=True, exist_ok=True)
    headers = sorted(
        p.name for p in INCLUDE_DIR.glob("*.h") if p.name != "include_asm.h"
    )
    stub = "\n".join(f'#include "{h}"' for h in headers) + "\n"

    cpp = shutil.which("gcc") or shutil.which("cpp")
    if not cpp:
        sys.exit("Erro: gcc/cpp não encontrado no PATH para gerar o contexto.")

    cmd = [cpp, "-E", "-P", "-D__CTX__", "-I", str(INCLUDE_DIR), "-x", "c", "-"]
    res = subprocess.run(cmd, input=stub, text=True, capture_output=True)
    if res.returncode != 0:
        sys.stderr.write(res.stderr)
        sys.exit("Erro ao gerar build/ctx.c com o pré-processador.")

    CTX_PATH.write_text(res.stdout, encoding="utf-8")
    return CTX_PATH


def run_m2c(asm_file: Path, ctx: Path) -> None:
    if not M2C_SCRIPT.is_file():
        sys.exit(
            "Erro: tools/m2c/m2c.py não encontrado.\n"
            "Instale no WSL com:\n"
            "  git clone https://github.com/matt-kempster/mips_to_c.git tools/m2c\n"
            "  .venv/bin/pip install pycparser"
        )

    cmd = [
        sys.executable,
        str(M2C_SCRIPT),
        "--target",
        "mips-gcc-c",
        "--context",
        str(ctx),
        str(asm_file),
    ]
    res = subprocess.run(cmd, text=True, capture_output=True)
    if res.returncode != 0:
        print(f"/* [m2c erro em {asm_file.name}]:\n{res.stderr.strip()}\n*/\n")
        return
    print(f"/* === {asm_file.stem} ({asm_file.relative_to(ROOT)}) === */")
    print(res.stdout.strip())
    print()


def main() -> None:
    parser = argparse.ArgumentParser(description="Roda m2c local com contexto automático.")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--func", help="Nome da função (ex.: func_800A13B0)")
    group.add_argument("--module", help="Pasta do módulo em asm/nonmatchings (ex.: ovl_menu/script_ops)")
    args = parser.parse_args()

    ctx = build_context()

    if args.func:
        matches = list(NONMATCHINGS_DIR.rglob(f"{args.func}.s"))
        if not matches:
            sys.exit(
                f"Erro: '{args.func}.s' não encontrado em {NONMATCHINGS_DIR}.\n"
                "Verifique se o módulo está como `c` em config/splat.us.yaml e rode `make split`."
            )
        run_m2c(matches[0], ctx)
    else:
        mod_dir = NONMATCHINGS_DIR / args.module
        if not mod_dir.is_dir():
            sys.exit(f"Erro: pasta não encontrada: {mod_dir}")
        asm_files = sorted(mod_dir.glob("*.s"))
        if not asm_files:
            print(f"Nenhuma função pendente em {mod_dir} — módulo 100% decompilado!")
            return
        for asm_file in asm_files:
            run_m2c(asm_file, ctx)


if __name__ == "__main__":
    main()
