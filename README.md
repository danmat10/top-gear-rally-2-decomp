# Top Gear Rally 2 (USA) — Decompilação N64

Projeto de estudo de engenharia reversa e *matching decompilation* de Nintendo 64 usando **Top Gear Rally 2 (USA)** (Saffire / Kemco, 1999).

> **Aviso:** Este repositório não contém a ROM original nem assets protegidos por direitos autorais. É necessário fornecer sua própria cópia legal de `Top Gear Rally 2 (USA).z64` para construir o projeto.

---

## Informações da ROM

| Campo | Valor |
| --- | --- |
| **Título** | `TOP GEAR RALLY 2` (`NL2E`, Rev 1.0, NTSC-U) |
| **Formato** | `.z64` (Big-Endian, 12 MB / `12.582.912` bytes) |
| **SHA-1** | `fed36b2202b28fc7ff6446ecba541413660d0630` |
| **CIC (Bootcode)** | `CIC-NUS-6102` |
| **SDK** | `libultra 2.0I` (`F3DEX 2.04` / `L3DEX 2.04`) |
| **Compilador** | `GCC 2.7.2` (KMC) + `Binutils 2.6` (`-G 0 -O2 -mips3 -mgp32 -mfp32`, `-O1` em `libc_conv`) |

---

## Arquitetura descoberta na ROM

| Segmento | Endereço ROM | VRAM | Descrição |
| --- | --- | --- | --- |
| `main` | `0x004470–0x038900` | `0x80003870` | Engine fixa na RAM (`boot`, loader, matemática, `libultra` e dados) |
| `ovl_menu` | `0x038900–0x04CC90` | `0x80099220` | Overlay 1 — Menu / Front-End, VM de scripts `.osi` e bindings nativos |
| `ovl_race` | `0x063120–0x0A0020` | `0x80099220` | Overlay 2 — Corrida / Gameplay (compartilha VRAM com `ovl_menu`) |
| `ufs_table` | `0x0AC380–0x0ACC70` | — | Tabela de diretório do sistema de arquivos (UFS) |
| `ufs_assets` | `0x0ACC70–0xC00000` | — | Assets comprimidos (RNC), bancos de áudio, pistas e carros |

---

## Progresso atual

O progresso é medido em **bytes de código (`.text`) decompilados em C** (desconsiderando assets comprimidos):

| Módulo | Segmento | Endereço ROM | Funções | Tamanho | Status |
| --- | --- | --- | --- | --- | --- |
| `src/boot.c` | `main` | `0x04470–0x04C00` | 14 / 14 | 1.936 B | 100% matching |
| `src/main_loader.c` | `main` | `0x0ACE0–0x0B1B0` | 5 / 5 | 1.232 B | 100% matching |
| `src/math_utils.c` | `main` | `0x0B1B0–0x0B5C0` | 14 / 14 | 1.040 B | 100% matching |
| `src/ovl_menu/script_stack.c` | `ovl_menu` | `0x3E4B0–0x3E7D0` | 9 / 9 | 800 B | 100% matching |
| `src/ovl_menu/script_types.c` | `ovl_menu` | `0x3E7D0–0x3F380` | 13 / 13 | 2.992 B | 100% matching |
| `src/ovl_menu/script_reader.c` | `ovl_menu` | `0x3F380–0x3F5D0` | 5 / 5 | 592 B | 100% matching |
| `src/ovl_menu/script_strings.c` | `ovl_menu` | `0x3F5D0–0x3FC10` | 8 / 8 | 1.600 B | 100% matching |
| `src/ovl_menu/script_misc.c` | `ovl_menu` | `0x3FC10–0x3FC30` | 2 / 2 | 32 B | 100% matching |
| `src/ovl_menu/script_expr.c` | `ovl_menu` | `0x3FC30–0x405E0` | 8 / 8 | 2.480 B | 100% matching |
| `src/ovl_menu/script_ops.c` | `ovl_menu` | `0x405E0–0x40F50` | 20 / 20 | 2.416 B | 100% matching |
| `src/ovl_menu/script_call.c` | `ovl_menu` | `0x40F50–0x411D0` | 4 / 4 | 640 B | 100% matching |
| `src/ovl_menu/script_binops.c` | `ovl_menu` | `0x411D0–0x42ED0` | 18 / 18 | 7.424 B | 100% matching |
| `src/ovl_menu/script_native.c` | `ovl_menu` | `0x42ED0–0x43640` | 3 / 3 | 1.904 B | 100% matching |
| `src/ovl_menu/script_array.c` | `ovl_menu` | `0x43640–0x43E60` | 7 / 7 | 2.080 B | 100% matching |
| `src/ovl_menu/script_arith.c` | `ovl_menu` | `0x43E60–0x454C0` | 29 / 29 | 5.728 B | 100% matching |
| `src/ovl_menu/bind_text.c` | `ovl_menu` | `0x454C0–0x45B70` | 15 / 15 | 1.712 B | 100% matching |
| `src/ovl_menu/bind_ui.c` | `ovl_menu` | `0x45B70–0x46D60` | 15 / 15 | 4.592 B | 100% matching |
| `src/ovl_menu/bind_fred.c` | `ovl_menu` | `0x46D60–0x47C80` | 12 / 12 | 3.872 B | 100% matching |
| `src/ovl_menu/script_runtime.c` | `ovl_menu` | `0x47C80–0x49080` | 34 / 34 | 5.120 B | 100% matching |
| `src/ovl_menu/libc_conv.c` | `ovl_menu` | `0x491C0–0x49440` | 4 / 4 | 640 B | 100% matching |
| **Total em C** | **20 módulos** | — | **239 funções** | **48.832 B (`0xBEC0`)** | **63,7%** de `ovl_menu` · **6,81%** do código total (~700 KB) |

**Símbolos mapeados em `config/symbol_addrs.txt`:** ~285 funções (SDK `libultra 2.0I`, `libc`, VM `.osi` completa e módulos nativos `Controller`, `Text`, `Graph`, `FredObject`, `Sound` e `Random`).

---

## Configuração do ambiente (WSL2 / Ubuntu)

1. **Dependências do sistema e ambiente Python:**
   ```bash
   sudo apt update
   sudo apt install -y build-essential binutils-mips-linux-gnu python3-pip python3-venv git curl
   python3 -m venv .venv
   .venv/bin/pip install "splat64[mips]" pycparser
   ```

2. **Toolchain original (`GCC 2.7.2` + `Binutils 2.6`), `m2c` e `asm-differ`:**
   ```bash
   mkdir -p tools/gcc-2.7.2 tools/binutils-2.6
   curl -L https://github.com/decompals/mips-gcc-2.7.2/releases/latest/download/gcc-2.7.2-linux.tar.gz \
     | tar -xz -C tools/gcc-2.7.2
   curl -L https://github.com/decompals/mips-binutils-2.6/releases/download/main/binutils-2.6-linux.tar.gz \
     | tar -xz -C tools/binutils-2.6
   git clone https://github.com/matt-kempster/mips_to_c.git tools/m2c
   git clone https://github.com/simonlindholm/asm-differ.git tools/asm-differ
   ```

3. **Coloque a ROM** `Top Gear Rally 2 (USA).z64` (ou `baserom.us.z64`) na raiz do projeto.

---

## Comandos principais

```bash
# Extrai assembly e assets da ROM conforme config/splat.us.yaml
make split

# Compila tudo e verifica se o SHA-1 bate 100% com a ROM original
make

# Salva o build OK em expected/ para usar com o asm-differ / objdiff
make expected

# Gera objdiff.json (Linux/WSL ou Windows chamando `wsl make`)
make objdiff-wsl

# Roda m2c local com contexto automático dos headers
make m2c FUNC=func_800XXXXX
make m2c MODULE=ovl_menu/nome_do_modulo

# Mostra o progresso de decompilação por módulo e total
make progress
```
