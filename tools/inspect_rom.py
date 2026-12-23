#!/usr/bin/env python3
"""
inspect_rom.py — Script didático de reconhecimento inicial de uma ROM de Nintendo 64 (.z64).

O que ele faz:
1. Confere formato (big-endian .z64) e calcula hashes (SHA-1 e MD5).
2. Lê o cabeçalho padrão de 64 bytes do N64 (0x0000..0x003F).
3. Identifica o chip de boot CIC analisando o IPL3 (0x0040..0x0FFF).
4. Mostra as primeiras instruções MIPS no ponto de entrada (0x1000).
5. Analisa o bloco inicial de 1 MB carregado pelo boot (0x1000..0x101000) para estimar
   onde há código MIPS, buscar pistas do SDK (libultra/RSP), compilador e compressões.
"""

from __future__ import annotations

import hashlib
import re
import struct
import sys
import zlib
from pathlib import Path

# CRC32 conhecidos dos chips de boot (IPL3, bytes 0x40..0x1000)
KNOWN_CICS = {
    0x6170A4A1: "CIC-NUS-6101 (Star Fox 64)",
    0x90BB6CB5: "CIC-NUS-6102 / 7101 (padrão mais comum)",
    0x0B050EE0: "CIC-NUS-6103 / 7103 (Banjo, Paper Mario, etc.)",
    0x98BC2C86: "CIC-NUS-6105 / 7105 (Zelda OoT/MM, Jet Force Gemini, etc.)",
    0xACC8580A: "CIC-NUS-6106 / 7106 (F-Zero X, Yoshi's Story, etc.)",
    0x009E9EA3: "CIC-NUS-7102 (Lylat Wars PAL)",
}

COUNTRY_CODES = {
    "A": "All / NTSC (Beta)",
    "D": "Alemanha (PAL)",
    "E": "América do Norte (NTSC-U)",
    "F": "França (PAL)",
    "I": "Itália (PAL)",
    "J": "Japão (NTSC-J)",
    "P": "Europa (PAL)",
    "S": "Espanha (PAL)",
    "U": "Austrália (PAL)",
}

MIPS_REGS = [
    "$zero", "$at", "$v0", "$v1", "$a0", "$a1", "$a2", "$a3",
    "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7",
    "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7",
    "$t8", "$t9", "$k0", "$k1", "$gp", "$sp", "$fp", "$ra",
]


def find_rom(cli_arg: str | None) -> Path:
    if cli_arg:
        p = Path(cli_arg)
        if not p.is_file():
            sys.exit(f"Erro: arquivo não encontrado: {p}")
        return p

    root = Path(__file__).resolve().parent.parent
    for preferred in ("baserom.us.z64", "baserom.z64"):
        candidate = root / preferred
        if candidate.is_file():
            return candidate

    z64_files = sorted(root.glob("*.z64"))
    if z64_files:
        return z64_files[0]

    sys.exit("Erro: nenhuma ROM .z64 encontrada na raiz do repositório.")


def decode_simple_mips(word: int, pc: int) -> str:
    """Decodificador mínimo apenas para visualizar o stub inicial em 0x1000."""
    if word == 0:
        return "nop"
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    sa = (word >> 6) & 0x1F
    fn = word & 0x3F
    imm = word & 0xFFFF
    simm = imm - 0x10000 if imm & 0x8000 else imm
    target = (pc & 0xF0000000) | ((word & 0x03FFFFFF) << 2)

    if op == 0x00:
        if fn == 0x08:
            return f"jr     {MIPS_REGS[rs]}"
        if fn == 0x09:
            return f"jalr   {MIPS_REGS[rd]}, {MIPS_REGS[rs]}"
        if fn == 0x21:
            return f"addu   {MIPS_REGS[rd]}, {MIPS_REGS[rs]}, {MIPS_REGS[rt]}"
        if fn == 0x25:
            return f"or     {MIPS_REGS[rd]}, {MIPS_REGS[rs]}, {MIPS_REGS[rt]}"
        if fn == 0x00:
            return f"sll    {MIPS_REGS[rd]}, {MIPS_REGS[rt]}, {sa}"
    elif op == 0x02:
        return f"j      0x{target:08X}"
    elif op == 0x03:
        return f"jal    0x{target:08X}"
    elif op == 0x04:
        br = pc + 4 + (simm << 2)
        return f"beq    {MIPS_REGS[rs]}, {MIPS_REGS[rt]}, 0x{br:08X}"
    elif op == 0x05:
        br = pc + 4 + (simm << 2)
        return f"bne    {MIPS_REGS[rs]}, {MIPS_REGS[rt]}, 0x{br:08X}"
    elif op == 0x08:
        return f"addi   {MIPS_REGS[rt]}, {MIPS_REGS[rs]}, {simm}"
    elif op == 0x09:
        return f"addiu  {MIPS_REGS[rt]}, {MIPS_REGS[rs]}, {simm} (0x{imm:04X})"
    elif op == 0x0D:
        return f"ori    {MIPS_REGS[rt]}, {MIPS_REGS[rs]}, 0x{imm:04X}"
    elif op == 0x0F:
        return f"lui    {MIPS_REGS[rt]}, 0x{imm:04X}"
    elif op == 0x23:
        return f"lw     {MIPS_REGS[rt]}, 0x{imm:04X}({MIPS_REGS[rs]})"
    elif op == 0x2B:
        return f"sw     {MIPS_REGS[rt]}, 0x{imm:04X}({MIPS_REGS[rs]})"
    return f".word  0x{word:08X}"


def analyze_code_map(data: bytes) -> None:
    """Varre a ROM em blocos de 64 KB contando instruções típicas de código MIPS."""
    print("\n=== 5. Mapa de densidade de código MIPS (blocos de 64 KB) ===")
    print("   Offset ROM       | jr $ra | addiu $sp,-X | sw $ra | Observação")
    print("   -----------------+--------+--------------+--------+---------------------------")

    block_size = 0x10000
    # Primeiro mostra os primeiros 16 blocos (1 MB inicial carregado pelo IPL3)
    # e também qualquer bloco posterior com alta concentração de código
    for offset in range(0, len(data), block_size):
        chunk = data[offset : offset + block_size]
        words = struct.unpack(f">{len(chunk) // 4}I", chunk[: (len(chunk) // 4) * 4])
        jr_ra = 0
        sp_alloc = 0
        sw_ra = 0
        for w in words:
            if w == 0x03E00008:  # jr $ra
                jr_ra += 1
            elif (w & 0xFFFF8000) == 0x27BD8000:  # addiu $sp, $sp, -N
                sp_alloc += 1
            elif (w & 0xFFFF0000) == 0xAFBF0000:  # sw $ra, X($sp)
                sw_ra += 1

        is_initial_mb = offset < 0x100000
        has_code = jr_ra >= 5 or sp_alloc >= 5
        if is_initial_mb or has_code:
            note = ""
            if offset == 0:
                note = "Header + IPL3 + início do código"
            elif has_code and is_initial_mb:
                note = "Provável código (.text) descomprimido"
            elif has_code:
                note = "Possível código / overlay descomprimido"
            elif is_initial_mb:
                note = "Provável dados (.rodata/.data) ou assets"
            print(f"   0x{offset:06X}-0x{offset + len(chunk):06X} | {jr_ra:6d} | {sp_alloc:12d} | {sw_ra:6d} | {note}")


def scan_strings_and_clues(data: bytes) -> None:
    print("\n=== 6. Pistas de SDK (libultra), Microcode RSP, Compilador e Strings ===")
    # Busca strings relevantes na ROM inteira (focando em assinaturas técnicas)
    keywords = [
        b"RSP", b"F3D", b"S2DEX", b"L3DEX", b"Gfx", b"libultra", b"Nintendo",
        b"SGI", b"GCC", b"IDO", b"Saffire", b"Kemco", b"BOSS", b"ASSERT",
        b".c", b"os", b"Thread", b"Audio", b"Sound", b"DMA", b"Memory",
    ]
    found: list[tuple[int, str]] = []
    # Varre principalmente os primeiros 2 MB (onde costuma estar código + rodata)
    scan_limit = min(len(data), 0x200000)
    for match in re.finditer(rb"[\x20-\x7E]{6,120}", data[:scan_limit]):
        raw = match.group(0)
        if any(k.lower() in raw.lower() for k in keywords):
            text = raw.decode("ascii", errors="ignore")
            found.append((match.start(), text))

    if found:
        print(f"   Encontradas {len(found)} strings com palavras-chave nos primeiros {scan_limit // 1024} KB (mostrando até 35):")
        for off, txt in found[:35]:
            print(f"   0x{off:06X}: {txt}")
    else:
        print("   Nenhuma string técnica óbvia encontrada nos primeiros 2 MB (possível compressão/ofuscação).")

    print("\n=== 7. Busca por cabeçalhos de compressão conhecidos na ROM inteira ===")
    magic_sigs = {
        b"Yaz0": "Yaz0 (Nintendo)",
        b"Yay0": "Yay0 (Nintendo)",
        b"MIO0": "MIO0 (Nintendo)",
        b"RNC\x01": "RNC method 1 (Rob Northen)",
        b"RNC\x02": "RNC method 2 (Rob Northen)",
        b"\x1f\x8b\x08": "gzip",
    }
    any_magic = False
    for sig, label in magic_sigs.items():
        positions = [m.start() for m in re.finditer(re.escape(sig), data)]
        if positions:
            any_magic = True
            sample = ", ".join(f"0x{p:X}" for p in positions[:6])
            extra = f" ... (+{len(positions) - 6})" if len(positions) > 6 else ""
            print(f"   {label:30s}: {len(positions):4d} ocorrência(s) -> {sample}{extra}")
    if not any_magic:
        print("   Nenhum magic header padrão (Yaz0/Yay0/MIO0/RNC/gzip) encontrado.")


def compiler_heuristics(data: bytes, entry_point: int) -> None:
    """Verifica heurísticas simples de compilador (IDO vs GCC) nas primeiras funções."""
    print("\n=== 8. Pistas de Compilador (heurística inicial no bloco de código) ===")
    # Analisa de 0x1000 até 0x80000 (ou fim da ROM)
    end = min(len(data), 0x80000)
    words = struct.unpack(f">{(end - 0x1000) // 4}I", data[0x1000:end])

    # Heurísticas clássicas de N64:
    # - GCC antigo (ou -O0) costuma usar frame pointer ($fp = reg 30): `move $fp, $sp` (0x03A0F021 / 0x03A0F025)
    # - IDO costuma usar `break 7` (0x0007000D) após divisão por zero quando compilado sem flags especiais,
    #   ou `teq $zero, reg` (GCC usa `break 7` ou `teq` dependendo da versão)
    # - `lui $gp` / uso de `$gp` em GCC vs IDO
    fp_moves = sum(1 for w in words if w in (0x03A0F021, 0x03A0F025))
    sw_fp = sum(1 for w in words if (w & 0xFFFF0000) == 0xAFBE0000)
    break7 = sum(1 for w in words if w == 0x0007000D)
    teq_zero = sum(1 for w in words if (w & 0xFC1F003F) == 0x00000034)
    # Em IDO com -O2, funções pequenas frequentemente têm `jr $ra` seguido de `addiu $sp, $sp, N` no delay slot
    epilogue_in_delay = 0
    for i in range(len(words) - 1):
        if words[i] == 0x03E00008 and (words[i + 1] & 0xFFFF8000) == 0x27BD0000:
            epilogue_in_delay += 1

    print(f"   Entry point (RAM):           0x{entry_point:08X}")
    print(f"   sw $fp, X($sp):              {sw_fp}")
    print(f"   move $fp, $sp:               {fp_moves}")
    print(f"   break 7 (div-by-zero):       {break7}")
    print(f"   teq $zero, reg:              {teq_zero}")
    print(f"   jr $ra + addiu $sp no slot:  {epilogue_in_delay}")
    print("   (Com o splat desmontando as funções, confirmaremos o compilador exato com 100% de certeza.)")


def main() -> None:
    rom_path = find_rom(sys.argv[1] if len(sys.argv) > 1 else None)
    data = rom_path.read_bytes()

    print(f"=== 1. Arquivo ===")
    print(f"   Caminho : {rom_path}")
    print(f"   Tamanho : {len(data):,} bytes ({len(data) / (1024 * 1024):.2f} MB)")
    print(f"   SHA-1   : {hashlib.sha1(data).hexdigest()}")
    print(f"   MD5     : {hashlib.md5(data).hexdigest()}")

    magic = data[0:4]
    if magic == b"\x80\x37\x12\x40":
        fmt = "Big-Endian (.z64) — formato ideal!"
    elif magic == b"\x37\x80\x40\x12":
        fmt = "Byte-Swapped (.v64) — precisa converter para .z64!"
    elif magic == b"\x40\x12\x37\x80":
        fmt = "Little-Endian (.n64) — precisa converter para .z64!"
    else:
        fmt = f"Desconhecido ({magic.hex()})"
    print(f"   Formato : {fmt}")

    # Cabeçalho N64 (0x00..0x3F)
    clock_rate, entry_point, release, crc1, crc2 = struct.unpack(">IIIII", data[0x04:0x18])
    title = data[0x20:0x34].decode("ascii", errors="replace").rstrip()
    media = chr(data[0x3B])
    cart_id = data[0x3C:0x3E].decode("ascii", errors="replace")
    country = chr(data[0x3E])
    version = data[0x3F]

    print("\n=== 2. Cabeçalho N64 (0x0000..0x003F) ===")
    print(f"   Título       : '{title}'")
    print(f"   Código Cart  : {media}{cart_id}{country} (Revisão 1.{version})")
    print(f"   Região       : {country} — {COUNTRY_CODES.get(country, 'Desconhecida')}")
    print(f"   Entry Point  : 0x{entry_point:08X}  <-- endereço na RAM onde 0x1000 é carregado!")
    print(f"   Clock Rate   : 0x{clock_rate:08X}")
    print(f"   Release/SDK  : 0x{release:08X}")
    print(f"   CRC1 / CRC2  : 0x{crc1:08X} / 0x{crc2:08X}")

    # Chip de boot CIC (IPL3 fica em 0x40..0x1000)
    ipl3_crc = zlib.crc32(data[0x40:0x1000]) & 0xFFFFFFFF
    cic_name = KNOWN_CICS.get(ipl3_crc, f"Desconhecido (CRC32 = 0x{ipl3_crc:08X})")
    print("\n=== 3. Bootcode / CIC (0x0040..0x0FFF) ===")
    print(f"   CIC          : {cic_name}")

    # Primeiras 16 instruções no Entry Point (offset ROM 0x1000)
    print("\n=== 4. Primeiras 16 instruções em 0x1000 (Entry Point) ===")
    for i in range(16):
        rom_off = 0x1000 + i * 4
        ram_addr = entry_point + i * 4
        word = struct.unpack(">I", data[rom_off : rom_off + 4])[0]
        disasm = decode_simple_mips(word, ram_addr)
        print(f"   ROM 0x{rom_off:04X} | RAM 0x{ram_addr:08X} | {word:08X} | {disasm}")

    analyze_code_map(data)
    scan_strings_and_clues(data)
    compiler_heuristics(data, entry_point)


if __name__ == "__main__":
    main()
