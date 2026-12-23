#!/usr/bin/env python3
"""
fix_symtab.py — Corrige o campo sh_info da seção .symtab em arquivos ELF32
big-endian gerados pelo GNU binutils 2.6 (1995).

O binutils 2.6 deixa de contar símbolos locais extras (como STT_FILE e
gcc2_compiled.) no campo sh_info da .symtab, o que faz linkers modernos
(mips-linux-gnu-ld) recusarem o .o com:
  `.symtab local symbol at index X (>= sh_info of X)`

Este script apenas atualiza sh_info para (último índice LOCAL + 1), sem
alterar nenhum byte de código ou dado.
"""

import struct
import sys
from pathlib import Path


def fix_elf_symtab(path: Path) -> None:
    data = bytearray(path.read_bytes())
    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 2:
        # Só atua em ELF32 big-endian (MIPS N64)
        return

    (e_shoff,) = struct.unpack(">I", data[32:36])
    e_shentsize, e_shnum = struct.unpack(">HH", data[46:50])

    modified = False
    for i in range(e_shnum):
        sh_pos = e_shoff + i * e_shentsize
        sh_type = struct.unpack(">I", data[sh_pos + 4 : sh_pos + 8])[0]
        if sh_type != 2:  # SHT_SYMTAB
            continue

        sh_offset, sh_size, _sh_link, sh_info, _sh_align, sh_entsize = struct.unpack(
            ">IIIIII", data[sh_pos + 16 : sh_pos + 40]
        )
        if sh_entsize == 0:
            continue

        num_syms = sh_size // sh_entsize
        new_sh_info = 0
        for s in range(num_syms):
            st_info = data[sh_offset + s * sh_entsize + 12]
            bind = st_info >> 4
            if bind == 0:  # STB_LOCAL
                new_sh_info = s + 1

        if new_sh_info != sh_info:
            struct.pack_into(">I", data, sh_pos + 28, new_sh_info)
            modified = True

    if modified:
        path.write_bytes(data)


def main() -> None:
    if len(sys.argv) < 2:
        sys.exit("Uso: fix_symtab.py <arquivo.o> [...]")
    for arg in sys.argv[1:]:
        fix_elf_symtab(Path(arg))


if __name__ == "__main__":
    main()
