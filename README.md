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

## Arquitetura descoberta na ROM

| Segmento | Endereço ROM | VRAM | Descrição |
| --- | --- | --- | --- |
| `main` | `0x004470–0x038900` | `0x80003870` | Engine fixa na RAM (`boot`, loader, matemática, `libultra` e dados) |
| `ovl_menu` | `0x038900–0x04CC90` | `0x80099220` | Overlay 1 — Menu / Front-End e VM de scripts (`.osi`) |
| `ovl_race` | `0x063120–0x0A0020` | `0x80099220` | Overlay 2 — Corrida / Gameplay (compartilha VRAM com `ovl_menu`) |
| `ufs_table` | `0x0AC380–0x0ACC70` | — | Tabela de diretório do sistema de arquivos (UFS) |
| `ufs_assets` | `0x0ACC70–0xC00000` | — | Assets comprimidos (RNC), bancos de áudio, pistas e carros |

---

## Progresso atual

O progresso em decomps de N64 é medido em **bytes de código (`.text`) decompilados em C** (desconsiderando assets comprimidos):

| Módulo | Segmento | Endereço ROM | Funções | Tamanho | Status |
| --- | --- | --- | --- | --- | --- |
| `src/boot.c` | `main` | `0x04470–0x04C00` | 14 / 14 | 1.936 B (`0x790`) | 100% matching |
| `src/main_loader.c` | `main` | `0x0ACE0–0x0B1B0` | 5 / 5 | 1.232 B (`0x4D0`) | 100% matching |
| `src/math_utils.c` | `main` | `0x0B1B0–0x0B5C0` | 14 / 14 | 1.040 B (`0x410`) | 100% matching |
| `src/ovl_menu/script_stack.c` | `ovl_menu` | `0x3E4B0–0x3E7D0` | 9 / 9 | 800 B (`0x320`) | 100% matching |
| `src/ovl_menu/script_reader.c` | `ovl_menu` | `0x3F380–0x3F5D0` | 5 / 5 | 592 B (`0x250`) | 100% matching |
| `src/ovl_menu/script_call.c` | `ovl_menu` | `0x40F50–0x411D0` | 4 / 4 | 640 B (`0x280`) | 100% matching |
| **Total em C** | — | — | **51 funções** | **6.240 B (`0x1860`)** | **2,30%** de `main` · **2,90%** de `ovl_menu` · **~0,87%** do código total (~700 KB) |

Símbolos da `libultra 2.0I` mapeados em `config/symbol_addrs.txt`: **39 símbolos** (OS, Threads, Scheduler, Cache/TLB, PI/SI/DMA, AI/DP/SP/VI, `memset`, `bzero` e `sqrtf`).

---

## Estrutura de pastas

```text
Top Gear Rally 2/
├── config/
│   ├── splat.us.yaml       # Mapa da ROM para o splat
│   ├── symbol_addrs.txt    # Símbolos nomeados (jogo + libultra)
│   └── aliases.ld          # Aliases de fronteira de overlays para o linker
├── include/
│   ├── types.h             # Tipos básicos (s8..u64, f32, f64) e structs N64
│   ├── ultra64.h           # Constantes e protótipos da libultra
│   ├── script_vm.h         # Struct ScriptStack e protótipos da VM (.osi)
│   ├── include_asm.h       # Macro INCLUDE_ASM para decompilação incremental
│   └── macro.inc           # Macros de assembly (glabel, jlabel, etc.)
├── src/
│   ├── boot.c              # Boot, threads, VI/Scheduler, framebuffers e áudio
│   ├── main_loader.c       # Alocador com cache/eviction, DMA e troca de overlays
│   ├── math_utils.c        # Utilitários matemáticos e vetores 3D
│   └── ovl_menu/
│       ├── script_stack.c  # Pilha tipada da VM de scripts (.osi)
│       ├── script_reader.c # Leitor de bytecode e create/destroy da VM
│       └── script_call.c   # Opcodes CALL, RETURN, JZ e JUMP da VM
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
