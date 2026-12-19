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
| **Compilador** | `GCC 2.7.2` (KMC) + `Binutils 2.6` (`-G 0 -O2 -mips3 -mgp32 -mfp32`) |

---

## Progresso atual

O progresso em decomps de N64 é medido em **bytes de código (`.text`) decompilados em C** (desconsiderando assets comprimidos e `libultra`):

| Módulo | Endereço ROM | Funções | Tamanho | Status |
| --- | --- | --- | --- | --- |
| `src/boot.c` | `0x04470–0x04C00` | 14 / 14 | 1.936 B (`0x790`) | 100% matching |
| `src/math_utils.c` | `0x0B1B0–0x0B5C0` | 14 / 14 | 1.040 B (`0x410`) | 100% matching |
| **Total em C** | — | **28 funções** | **2.976 B (`0xBA0`)** | **1,63%** do seg. `main` (182 KB) / **~0,42%** do código total (~700 KB) |

Símbolos da `libultra 2.0I` mapeados em `config/symbol_addrs.txt`: **35 símbolos** (OS, Threads, Scheduler, Cache/TLB, PI/SI, AI/DP/SP/VI e `sqrtf`).

---

## Estrutura de pastas

```text
Top Gear Rally 2/
├── config/
│   ├── splat.us.yaml       # Mapa da ROM para o splat
│   └── symbol_addrs.txt    # Símbolos nomeados (jogo + libultra)
├── include/
│   ├── types.h             # Tipos básicos (s8..u64, f32, f64)
│   ├── ultra64.h           # Constantes, tipos e protótipos da libultra
│   ├── include_asm.h       # Macro INCLUDE_ASM para decompilação incremental
│   └── macro.inc           # Macros de assembly (glabel, jlabel, etc.)
├── src/
│   ├── boot.c              # Boot, threads, VI/Scheduler, framebuffers e áudio
│   └── math_utils.c        # Utilitários matemáticos e vetores 3D
├── tools/
│   └── inspect_rom.py      # Script de reconhecimento inicial da ROM
├── diff_settings.py        # Configuração do asm-differ
└── Makefile                # Automação de split, build, check e expected
```

---

## Configuração do ambiente (WSL2 / Ubuntu)

1. **Dependências do sistema e ambiente Python:**
   ```bash
   sudo apt update
   sudo apt install -y build-essential binutils-mips-linux-gnu python3-pip python3-venv git curl
   python3 -m venv .venv
   .venv/bin/pip install "splat64[mips]"
   ```

2. **Toolchain original (`GCC 2.7.2` + `Binutils 2.6`) e `asm-differ`:**
   ```bash
   mkdir -p tools/gcc-2.7.2 tools/binutils-2.6
   curl -L https://github.com/decompals/mips-gcc-2.7.2/releases/latest/download/gcc-2.7.2-linux.tar.gz \
     | tar -xz -C tools/gcc-2.7.2
   curl -L https://github.com/decompals/mips-binutils-2.6/releases/download/main/binutils-2.6-linux.tar.gz \
     | tar -xz -C tools/binutils-2.6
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

# Salva o build OK em expected/ para usar com o asm-differ
make expected

# Compara uma função em tempo real enquanto você edita o .c
.venv/bin/python3 tools/asm-differ/diff.py -mwo <nome_da_funcao>
```
