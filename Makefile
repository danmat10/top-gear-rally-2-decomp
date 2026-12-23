TARGET      := tgr2
BASEROM     := baserom.us.z64
BUILD_DIR   := build
SPLAT_YAML  := config/splat.us.yaml
LD_SCRIPT   := $(BUILD_DIR)/$(TARGET).ld
ELF         := $(BUILD_DIR)/$(TARGET).elf
ROM         := $(BUILD_DIR)/$(TARGET).z64
MAP         := $(BUILD_DIR)/$(TARGET).map
SHA1_EXPECT := fed36b2202b28fc7ff6446ecba541413660d0630

# Usa o Python do .venv se existir, senão usa python3 do sistema
PYTHON      := $(shell if [ -x .venv/bin/python3 ]; then echo .venv/bin/python3; else echo python3; fi)

# Toolchain original da época (igual ao decomp.me): GCC 2.7.2 + Binutils 2.6
GCC_DIR      := tools/gcc-2.7.2
BINUTILS_DIR := tools/binutils-2.6
CC           := COMPILER_PATH=$(GCC_DIR) $(GCC_DIR)/gcc
CFLAGS       := -G 0 -O2 -mips3 -mgp32 -mfp32 -Iinclude
AS_OLD       := $(BINUTILS_DIR)/as
AS_OLD_FLAGS := -EB -G 0 -mips3 -Iinclude

# Binutils moderno do sistema para montar asm/ do splat e linkar a ROM final
CROSS       := mips-linux-gnu-
AS          := $(CROSS)as
LD          := $(CROSS)ld
OBJCOPY     := $(CROSS)objcopy

ASFLAGS     := -EB -mtune=vr4300 -march=vr4300 -mabi=32 -G0 -Iinclude
LDFLAGS     := -T $(LD_SCRIPT) \
               -T config/undefined_funcs_auto.txt \
               -T config/undefined_syms_auto.txt \
               -Map $(MAP) \
               --no-check-sections \
			   -T config/aliases.ld

C_FILES     := $(shell find src -type f -name '*.c' 2>/dev/null)
# Ignora asm/nonmatchings (eles são incluídos dentro dos .c via INCLUDE_ASM)
S_FILES     := $(shell find asm -path asm/nonmatchings -prune -o -type f -name '*.s' -print 2>/dev/null)
BIN_FILES   := $(shell find assets -type f -name '*.bin' 2>/dev/null)
O_FILES     := $(C_FILES:%=$(BUILD_DIR)/%.o) $(S_FILES:%=$(BUILD_DIR)/%.o) $(BIN_FILES:%=$(BUILD_DIR)/%.o)

.PHONY: all split check expected m2c objdiff objdiff-wsl progress clean distclean

all: check

# Salva uma cópia de referência do build OK para o asm-differ (modo -o)
expected: check
	rm -rf expected
	mkdir -p expected
	cp -r $(BUILD_DIR) expected/$(BUILD_DIR)

# Copia a ROM original para baserom.us.z64 (sem espaços no nome) se ainda não existir
$(BASEROM):
	@if [ -f "Top Gear Rally 2 (USA).z64" ]; then \
		cp "Top Gear Rally 2 (USA).z64" "$(BASEROM)"; \
	else \
		echo "Erro: coloque 'Top Gear Rally 2 (USA).z64' ou '$(BASEROM)' na raiz."; \
		exit 1; \
	fi

# 1) Fatia a ROM usando o splat
split: $(BASEROM)
	rm -rf asm assets
	@mkdir -p $(BUILD_DIR)
	$(PYTHON) -m splat split $(SPLAT_YAML)

# 2) Compila/monta todos os .c, .s e .bin e verifica se o SHA-1 bate 100%
check: $(ROM)
	@echo "$(SHA1_EXPECT)  $(ROM)" | sha1sum -c -

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(O_FILES) $(LD_SCRIPT)
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@

# Compila arquivos C com o par original GCC 2.7.2 + Binutils 2.6 (sem gambiarras!)
$(BUILD_DIR)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -S $(CFLAGS) -o $(BUILD_DIR)/$*.s $<
	$(AS_OLD) $(AS_OLD_FLAGS) -o $@ $(BUILD_DIR)/$*.s
	$(PYTHON) tools/fix_symtab.py $@

# Monta arquivos Assembly MIPS (.s -> .s.o)
$(BUILD_DIR)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# Empacota blocos binários (.bin -> .bin.o) com a mesma ABI MIPS do assembler
$(BUILD_DIR)/%.bin.o: %.bin
	@mkdir -p $(dir $@)
	printf '.section .data\n.incbin "$<"\n' | $(AS) $(ASFLAGS) -o $@ -

# Roda m2c local com contexto automático:
#   make m2c FUNC=func_800A13B0
#   make m2c MODULE=ovl_menu/script_ops
m2c:
	@if [ -n "$(FUNC)" ]; then \
		$(PYTHON) tools/m2c_helper.py --func "$(FUNC)"; \
	elif [ -n "$(MODULE)" ]; then \
		$(PYTHON) tools/m2c_helper.py --module "$(MODULE)"; \
	else \
		echo "Uso: make m2c FUNC=func_800A13B0   OU   make m2c MODULE=ovl_menu/script_ops"; \
	fi

# Gera objdiff.json (Linux/WSL ou Windows chamando `wsl make`)
objdiff:
	$(PYTHON) tools/gen_objdiff.py

objdiff-wsl:
	$(PYTHON) tools/gen_objdiff.py --wsl

# Mostra o progresso de decompilação por módulo e total
progress:
	$(PYTHON) tools/progress.py

clean:
	rm -rf $(BUILD_DIR)

distclean: clean
	rm -rf asm assets config/undefined_funcs_auto.txt config/undefined_syms_auto.txt

build/src/ovl_menu/libc_conv.c.o: CFLAGS := -G 0 -O1 -mips3 -mgp32 -mfp32 -Iinclude