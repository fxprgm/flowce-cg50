# FlowCE on the fx-CG50: first pass (2026-10-08)

A copy of github tommyb3ll/FlowCE (+ its `src/giac` submodule) built for the fx-CG50 with
sh-elf-gcc and gint. **Status: boots and computes in the emulator** (`7`, `1/7 ≈ 0.142857`,
`2^100` exact, `1/3+1/6 = 1/2`, `∫x² dx = x³/3 + C`). Not tried on the real calculator yet.

## Build
```
export PATH="/opt/homebrew/opt/gnu-getopt/bin:/opt/homebrew/bin:$HOME/.local/bin:$PATH"
make -C cg50 -j10          # -> cg50/FlowCE.g3a ; ./summary.sh lists per-file errors after make -k
```
Run in the emulator (probe tests, untracked file `casio-cg50/emu_go/flowce_probe_test.go`):
```
FLOWCE_KEYS='2,+,3,Enter,shot' go -C emu_go test -tags probe -run 'TestFlowCEKeys$' -v
FLOWCE_BP=<hex,...> FLOWCE_KEYS=... [FLOWCE_RET=1] ... -run 'TestFlowCEBreak$'   # breakpoints, gen decoder
```
Keys are webui names (`resolveKey`) or raw `row-col` (X,θ,T = 6-6, F2 = 5-9). Frames go to $TMPDIR.

## How it is put together
- **giac is built as `-DTICE -DCG50`** (+ `-DMP_16BIT`), like FlowCE's own host build
  (`tools/hostgiac`: `-DTICE -DHOSTGIAC` + `host.patch`). The old `FXCG` path in this tree is
  rotted: its `alias_gen` lacks the `reserved` field `gen` has, so every static constant is
  misread ("Invalid dimension" on any input). `CG50` carve-outs are where TICE means "eZ80".
- `gen` keeps TICE's 8-byte layout (value, subtype@4, type@5). Without DOUBLEVAL a double fills
  the 8 bytes and `type` overwrites byte 5 (big-endian: mantissa bits 16-23): ~8-9 significant
  digits, still more than the CE (its double is a 32-bit float).
- `compat/`: the CE toolchain API (`sys/lcd.h`, `ti/*.h`, `debug.h`...) and C++ headers
  (`new`, `cmath`...) over fxlibc. `prelude.h` (force-included) undoes fxlibc's abs/ctype macros.
- `platform/ce_gint.c`: 8 bpp shadow screen (`lcd_Ram`, 396x224 = the display) + CE palette
  (1555) -> 16 bpp VRAM on `sync_screen()`; CG50 keys -> TI scan codes (k_csdk.c's getkey does the
  rest); RTC; appvars **in RAM only**; TI-OS reals/matrices/equations stubbed.
  `platform/giac_cg50.cc`: `control_c` (AC/ON or EXIT stops), keys typed meanwhile are queued.
- `k_csdk.c`, `graphic.c` (KhiCAS's per-port files) compile almost unchanged.

## 24-bit traps found (fixed under CG50 or made size-generic)
- `freeslotpos()` (kgen.cc, small-block pools): shifts for 24-bit ints -> returned used slots,
  objects overlapped (`2+3` gave 0). Now `__builtin_ctz`.
- `(x>>23)` / `unsigned(r)>>23` sign tests (gen.h smod_adjust, kvecteur.cc, kusual.cc _irem)
  -> `>>(NBYTES_INT-1)`.
- `char buf[sizeof("-8388608")]` buffers for sprintf of ints -> 32-bit sizes.
- function-pointer "quoted" flag is bit 23: kept; `GIAC_FUNC_MASK` clears only that bit on CG50.
- `new_ref_vecteur` / `new_ref_eqwdata` layout pokes -> placement new / memset (as hostgiac).
- main.cc: the CE's flash-window check made `main` return at once; eZ80 asm (stack switch,
  glyph blitter `ui_blit2_code`), the boot-ROM call in vGL_End: excluded.
Still there, harmless: `val!=1<<23` sentinels; ALLOCSMALL bitmaps init 0xffffff (top 8 slots of
each word unused).

## Size: the hard limit
The OS refuses a .g3a over 2 MiB (emulator install.go: FUN_8002d1a4). FlowCE.g3a = 2,074,808
bytes: **~22 KB left**. Next: LTO (the CE build uses it), -Os everywhere, drop unused giac parts,
or move data out of the add-in.

## Screen layout (2026-10-09)
Native 396x224: `UI_W/UI_H`, `LCD_WIDTH_PX/LCD_HEIGHT_PX`, `VIR_LCD_PIX_W/H`, compat `LCD_WIDTH/HEIGHT`
are 396x224 under CG50. Hand-placed 320/240 numbers in focus*.cc became `UI_W - n` / `UI_H - 22`
(same values on the CE). Soft keys: `UI_FK_W`/`UI_FK_X(i)` (ui_gfx.h), 66 px = the CG50's six F
keys; F6 is labelled mode (2nd: quit). console.cc's `(y<<8)+(y<<6)` (= y*320) -> `y*LCD_WIDTH_PX`.
The broken ∫/Σ/icons were NOT FlowCE's: the emulator's `div0u` left T set, so gcc's
`__sdivsi3_i4i` came out 2^24 off (fixed in casio-cg50 emu/cpu.py + emu_go/cpu.go, conformance
cases div0u_clears_t, div1_full_quotient_100_7_t_set).

## Known gaps / next steps
- Key hints still name TI keys ("math templates", 2nd, enter...): the CG50 names (OPTN, SHIFT, EXE).
- Graph view: the trace header and axis labels overlap a little.
- Keyboard: TI scan-code emulation; ALPHA letters follow TI positions, not the Casio labels.
  Needs a Casio-native getkey (k_csdk.c's switch) + FlowCE's key hints/labels.
- "Calculating" animation (focus.cc) needs the CE's 32 kHz `clock()`; files in RAM only
  (gint BFile for persistence); `iskeydown`; battery level; OOM reserve around malloc.
- No regression run yet: FlowCE's ~900-problem corpus (tools/emu, tools/hostgiac) should be run
  through the CG50 build (emulator) and diffed against the CE answers.
