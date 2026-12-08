# ============================================================================
# Aerobiz Supersonic (Genesis/Mega Drive) - Reassembly Build System
# ============================================================================

PYTHON = python3
BUILD_DIR = build
BUILD_TOOLS_DIR = build-tools
VASM_SOURCE_DIR = $(BUILD_TOOLS_DIR)/vasm
VASM_SOURCE_COMMIT = 2516daa63ddd61744dfaae72b829002fb22c2cfe
ASM = $(BUILD_TOOLS_DIR)/vasmm68k_mot
DISASM_DIR = disasm
TOOLS_DIR = tools

ORIGINAL_ROM = Aerobiz Supersonic (USA).gen
OUTPUT_ROM = $(BUILD_DIR)/aerobiz.bin
CJK_FONT ?= /usr/share/fonts/truetype/arphic/uming.ttc

ASMFLAGS = -Fbin -m68000 -no-opt -spaces -quiet
M68K_SRC = $(DISASM_DIR)/aerobiz.asm

.PHONY: all dirs tools assets clean verify help

all: dirs tools assets $(OUTPUT_ROM)

dirs:
	@mkdir -p $(BUILD_DIR) $(BUILD_TOOLS_DIR)

tools: $(ASM)

assets: localization/zh_TW/string_catalog.csv tools/build_zh_font.py tools/build_translation_blob.py tools/encode_zh_strings.py tools/validate_localization.py
	$(PYTHON) tools/validate_localization.py
	$(PYTHON) tools/build_zh_font.py --font $(CJK_FONT)
	$(PYTHON) tools/encode_zh_strings.py
	$(PYTHON) tools/build_translation_blob.py

$(ASM):
	@echo "==> Building VASM Motorola 68000 assembler..."
	@mkdir -p $(BUILD_TOOLS_DIR)
	git init $(VASM_SOURCE_DIR)
	git -C $(VASM_SOURCE_DIR) remote add origin https://github.com/siemens-mobile-hacks/vasm.git
	git -C $(VASM_SOURCE_DIR) fetch --depth 1 origin $(VASM_SOURCE_COMMIT)
	git -C $(VASM_SOURCE_DIR) checkout --detach FETCH_HEAD
	$(MAKE) -C $(VASM_SOURCE_DIR) CPU=m68k SYNTAX=mot
	cp $(VASM_SOURCE_DIR)/vasmm68k_mot $(ASM)
	@echo "==> VASM ready: $(ASM)"

$(OUTPUT_ROM): $(M68K_SRC) $(DISASM_DIR)/sections/section_0B0000.asm $(DISASM_DIR)/sections/section_0C0000.asm $(DISASM_DIR)/sections/section_0D0000.asm $(DISASM_DIR)/sections/section_0E0000.asm $(DISASM_DIR)/sections/section_0F0000.asm $(DISASM_DIR)/modules/68k/text/ChineseTextRenderer.asm | $(ASM) assets
	@echo "==> Assembling 68000 code..."
	$(ASM) $(ASMFLAGS) -o $@ $<
	@echo "ROM size: `stat -c%s $@` bytes"
	@test `stat -c%s $@` -eq 1048576 || (echo "ERROR: expected a 1 MiB ROM image"; exit 1)
	$(PYTHON) tools/fix_rom_checksum.py $@
	$(PYTHON) tools/verify_zh_rom.py $@
	@echo "==> Build complete: $@"
	@ls -lh $@

verify: $(OUTPUT_ROM)
	@if [ -f "$(ORIGINAL_ROM)" ]; then \
		echo "==> Comparing ROM checksums..."; \
		ORIG_MD5=$$(md5sum "$(ORIGINAL_ROM)" | cut -d' ' -f1); \
		NEW_MD5=$$(md5sum "$(OUTPUT_ROM)" | cut -d' ' -f1); \
		if [ "$$ORIG_MD5" = "$$NEW_MD5" ]; then \
			echo "==> MATCH: ROMs are byte-identical ($$ORIG_MD5)"; \
		else \
			echo "==> MISMATCH: original $$ORIG_MD5 / rebuilt $$NEW_MD5"; \
			exit 1; \
		fi \
	else \
		echo "==> Original ROM not found: $(ORIGINAL_ROM)"; \
		echo "    Build size was checked; byte-identical verification requires your own ROM."; \
	fi

disasm-at:
	@if [ -f "$(ORIGINAL_ROM)" ]; then \
		$(PYTHON) $(TOOLS_DIR)/m68k_disasm.py "$(ORIGINAL_ROM)" $(OFFSET) $(COUNT); \
	else \
		echo "==> Original ROM not found: $(ORIGINAL_ROM)"; \
	fi

clean:
	rm -rf $(BUILD_DIR) $(BUILD_TOOLS_DIR)

help:
	@echo "Aerobiz Supersonic disassembly build"
	@echo "  make all       Build the 1 MiB ROM"
	@echo "  make tools     Build the VASM assembler"
	@echo "  make assets    Generate custom-codepage text, 16x16 font and pointer-map assets"
	@echo "  make verify    Compare against your own original ROM"
	@echo "  make clean     Remove generated build files"
