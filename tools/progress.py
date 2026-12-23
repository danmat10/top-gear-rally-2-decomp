#!/usr/bin/env python3
"""
progress.py — Calcula o progresso de decompilação a partir de config/splat.us.yaml e asm/nonmatchings/.
"""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SPLAT_YAML = ROOT / "config" / "splat.us.yaml"
NONMATCHINGS_DIR = ROOT / "asm" / "nonmatchings"

# Totais aproximados de .text conhecidos na ROM
MAIN_TEXT_TOTAL = 0x30E70 - 0x4470     # 182.784 B (seg. main)
OVL_MENU_TEXT_TOTAL = 0x49A50 - 0x38900 # 70.000 B (ovl_menu)
TOTAL_CODE_EST = 700 * 1024             # ~700 KB de código descomprimido na ROM


def parse_c_subsegments() -> list[tuple[str, int, int]]:
    """Extrai (nome, rom_start, rom_end) de cada subsegmento `c` em config/splat.us.yaml."""
    lines = SPLAT_YAML.read_text(encoding="utf-8").splitlines()
    subsegs: list[tuple[int, str, str]] = []
    for line in lines:
        m = re.match(r"\s*-\s*\[\s*(0x[0-9A-Fa-f]+)\s*,\s*(\w+)\s*,\s*([^\]]+)\]", line)
        if m:
            addr = int(m.group(1), 16)
            kind = m.group(2).strip()
            name = m.group(3).strip()
            subsegs.append((addr, kind, name))

    result = []
    for i, (addr, kind, name) in enumerate(subsegs):
        if kind == "c" and i + 1 < len(subsegs):
            end_addr = subsegs[i + 1][0]
            result.append((name, addr, end_addr))
    return result


def pending_bytes(mod_name: str) -> tuple[int, int]:
    """Retorna (num_funcoes_pendentes, bytes_pendentes) em asm/nonmatchings/<mod_name>/."""
    d = NONMATCHINGS_DIR / mod_name
    if not d.is_dir():
        return 0, 0
    count = 0
    total_b = 0
    for s_file in d.glob("*.s"):
        count += 1
        text = s_file.read_text(encoding="utf-8", errors="ignore")
        insns = sum(1 for l in text.splitlines() if l.strip().startswith("/* "))
        total_b += insns * 4
    return count, total_b


def main() -> None:
    mods = parse_c_subsegments()
    total_done = 0
    total_mod_bytes = 0

    print("=== Progresso de Decompilação — Top Gear Rally 2 (USA) ===\n")
    print(f"  {'Módulo':26s} | {'Feito / Total':17s} | {'%':6s} | Pendentes")
    print("  " + "-" * 68)

    for name, start, end in mods:
        size = end - start
        pend_cnt, pend_b = pending_bytes(name)
        done = max(0, size - pend_b)
        pct = (done / size * 100) if size else 0.0
        total_done += done
        total_mod_bytes += size
        status = "100%!" if pend_cnt == 0 else f"{pend_cnt} func(s)"
        print(f"  {name:26s} | {done:6d} / {size:6d} B | {pct:5.1f}% | {status}")

    print("  " + "-" * 68)
    print(f"\n  Total decompilado em C : {total_done:,} bytes (0x{total_done:X})")
    print(f"  vs. seg. main (182 KB) : {total_done / MAIN_TEXT_TOTAL * 100:.2f}%")
    print(f"  vs. código total (~700K): {total_done / TOTAL_CODE_EST * 100:.2f}%")


if __name__ == "__main__":
    main()
