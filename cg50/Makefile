# First-pass build of FlowCE's tree for the fx-CG50 (sh-elf-gcc + gint).
# make -k -j8  -> obj/**.o, logs in log/ (one per file); ./summary.sh counts errors.
SYSROOT := $(shell fxsdk path sysroot)
SRC := ../src
CC  := sh-elf-gcc
CXX := sh-elf-g++
ARCH := -m4-nofpu -mb -ffreestanding -nostdlib -Wa,--dsp -DTARGET_FXCG50 -DFXCG50 -D__BSD_VISIBLE=1 -D__XSI_VISIBLE=700 -include compat/prelude.h
# Features: upstream's UNITS=1 build (makefile: units, KhiCAS's plot viewer and script editor; no
# Python syntax). STEPS=1 is upstream's released FlowCE.b84 (steps, its graph screen, statistics; no
# units here): 2026-11-19 about 2.20 MB as a .g3a even with LTO, over the OS's 2 MiB limit (NOTES.md)
STEPS ?= 0
FEATURES := -DWITH_LAPLACE -DWITH_DESOLVE -DWITH_EQW
ifeq ($(STEPS),1)
FEATURES += -DFLOWCE_STEPS -DWITH_STATS
else
FEATURES += -DWITH_UNITS -DWITH_EDITOR -DWITH_PLOT
endif
DEFS := -DTICE -DCG50 -DMP_16BIT -DFLOWCE -DHAVE_CONFIG_H -DXLIGHT -DCOMPILE_FOR_STABILITY $(FEATURES)
# LTO (as the CE build): about 90 KB less; without it the .g3a is over 2 MiB (2,119,288 B)
LTO ?= -flto=auto
INC := -Icompat -I$(SRC) -I$(SRC)/tommath -I../ustl
WARN := -w
CFLAGS := $(ARCH) -Os $(LTO) $(DEFS) $(INC) $(WARN) -ffunction-sections -fdata-sections -MMD -MP
CXXFLAGS := $(CFLAGS) -std=gnu++14 -fno-rtti -fno-exceptions -fno-threadsafe-statics -fno-sized-deallocation -fpermissive

SRCS := $(wildcard $(SRC)/*.c $(SRC)/*.cc $(SRC)/giac/*.cc $(SRC)/tommath/*.c $(SRC)/ustl/*.cc)
# the CE allocator (a heap in the VRAM): replaced by gint's malloc (platform/)
SRCS := $(filter-out $(SRC)/allocator_custom.c,$(SRCS))
PSRCS := $(wildcard platform/*.c platform/*.cc)
POBJS := $(patsubst platform/%,obj/platform/%.o,$(PSRCS))
OBJS := $(patsubst $(SRC)/%,obj/%.o,$(SRCS))

LIB := $(SYSROOT)/sh3eb-elf/lib
ICONS := $(HOME)/.local/share/fxsdk/assets

all: FlowCE.g3a
FlowCE.g3a: flowce.elf
	sh-elf-objcopy -O binary -R .bss -R .gint_bss $< flowce.bin
	fxgxa --g3a -n FlowCE --icon-uns=$(ICONS)/icon-cg-uns.png --icon-sel=$(ICONS)/icon-cg-sel.png flowce.bin -o $@
	@sh-elf-size $<
flowce.elf: $(OBJS) $(POBJS)
	$(CXX) -Os $(LTO) -m4-nofpu -mb -nostdlib -Wl,--no-warn-rwx-segments -T $(LIB)/fxcg50.ld -Wl,--gc-sections -Wl,-Map=flowce.map $^ -L$(LIB) -Wl,--start-group -lgint-cg -lc -lopenlibm -lgcc -Wl,--end-group -o $@
obj/%.c.o: $(SRC)/%.c
	@mkdir -p $(dir $@) $(dir log/$*)
	@$(CC) $(CFLAGS) -c $< -o $@ > log/$*.c.log 2>&1 || (echo "FAIL $*.c"; false)
obj/%.cc.o: $(SRC)/%.cc
	@mkdir -p $(dir $@) $(dir log/$*)
	@$(CXX) $(CXXFLAGS) -c $< -o $@ > log/$*.cc.log 2>&1 || (echo "FAIL $*.cc"; false)
obj/platform/%.c.o: platform/%.c
	@mkdir -p $(dir $@) log/platform
	@$(CC) $(CFLAGS) -c $< -o $@ > log/platform/$*.c.log 2>&1 || (echo "FAIL platform/$*.c"; false)
obj/platform/%.cc.o: platform/%.cc
	@mkdir -p $(dir $@) log/platform
	@$(CXX) $(CXXFLAGS) -c $< -o $@ > log/platform/$*.cc.log 2>&1 || (echo "FAIL platform/$*.cc"; false)
clean:
	rm -rf obj log flowce.elf flowce.bin flowce.map FlowCE.g3a
.PHONY: all clean
-include $(OBJS:.o=.d) $(POBJS:.o=.d)
