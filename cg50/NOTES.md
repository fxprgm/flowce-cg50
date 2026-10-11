# FlowCE on the fx-CG50: first pass (2026-10-08)

A copy of github tommyb3ll/FlowCE (+ its `src/giac` submodule) built for the fx-CG50 with
sh-elf-gcc and gint. **Status: runs on the real calculator** (2026-10-10, upstream v1.9: the
user checked that everything works and looks good). **2026-11-19: rebased on upstream FlowCE 2.4**
(68cddf6, 262 commits after v1.9; giac 054c86b on its `dev/ux-speed` branch): emulator only so far,
**not yet tried on the calculator**. In the emulator: `2^100` exact, `1/7 ≈ 0.142857`,
`1/3+1/6 = 1/2`, `∫x² dx = x³/3 + C`, `∫sin(x)·x dx`, `log₂(8) = 3` (2.4's log with a base),
`factor(x³+125)`, `solve(x²-2,x)`, `2.^100`, `2.^-100`, `2.^400`, the F1/F2/F5/F6 cards, KhiCAS's
plot viewer (F5 1, + zooms).

## What gets built (2026-11-19)
Upstream now has several builds (makefile): the released **FlowCE 2.x** is `STEPS=1` (steps, its own
graph screen `focus_graph.cc`, statistics; no Python syntax, no KhiCAS plot viewer); **KhiCAS + Flow**
is `KHICAS=1`; the plain build (`UNITS=1`: units, KhiCAS's plot viewer and script editor) is what
this port was at v1.9. `cg50/Makefile` builds that one by default (it still says v1.9.1 in the
status bar: upstream's label for it) and **with LTO** (`LTO=-flto=auto`; `make LTO=` without):
- default (units, plot, editor), LTO: **2,027,612 B**, 69.5 KB under 2 MiB. Without LTO 2,119,288
  (over). LTO is new here: only the emulator has run it so far.
- `STEPS=1` (no units): about **2.20 MB** even with LTO, ~100 KB over the limit (with units +45 KB,
  statistics are 17 KB, desolve 11 KB, `-finline-limit=0 -fno-inline-small-functions` 10 KB). It
  compiles and links (ld: `rom` overflow); not run. Needs a real cut (the steps engine `steps.cc`
  is ~180 KB, the graph screen ~55 KB) or code outside the add-in (dl_cg50).

## Keeping up with upstream (2026-10-10)
- **Branches:** the port is ONE commit on branch `cg50-port`, in FlowCE and in `src/giac`. `main`
  follows `origin/main`. The submodule pointer on `cg50-port` is the rebased giac commit.
- **To update:** `git fetch` in both repos. Run `git rebase origin/main` in `src/giac` first, then
  in FlowCE (resolve the `src/giac` pointer to the rebased giac commit). Rebuild with `make -C cg50`.
- **giac's branch:** from 2.0 upstream FlowCE pins giac commits on `dev/ux-speed`, not giac's
  `main` (stuck at a205719): rebase onto the commit `origin/main:src/giac` names
  (`git rebase --onto <it> <old base> cg50-port`). Backups of the pre-2.4 port: branches
  `cg50-port-backup-2026-11-19` in both repos.
- **v1.9 rebase conflicts:**
  - `gen.h`: upstream added TICE-only 24-bit pointer fast paths in `unary_function_ptr ==`,
    guarded here with `!defined(CG50)`.
  - `kgen.cc`: the allocator was rewritten upstream (byte bitmaps, 256-slot pools; it works at
    any int width), so ours was dropped.
- **2.4 rebase (2026-11-19):** giac rebased cleanly; FlowCE conflicted in focus.cc, focus_menu.cc,
  focus_catalog.cc (upstream's new layouts: `FOCUS_SB`/`FOCUS_MB`, `focus_tab_open_box`, TI look,
  KhiCAS + Flow), main.cc, ui_gfx.c: upstream's side taken, then `32 + 64 * i` -> `UI_FK_X(i)`,
  `cx ± 32`/`64`/`60`/`62` -> `UI_FK_W` forms, 280/286/292/296/306/310 widths -> `UI_W - n` again.
  New CE-only code found and guarded or ported:
  - giac `GIAC_SQRT_INTMAX` 2896 and kezgcd's "no int fast path" are for 24-bit ints: `!CG50`.
  - kgen.cc `sprintfdouble`: the new subnormal case decodes a binary32 (the CE's double): CG50
    scales its 64-bit double instead. And (old, found now) `float pow1000` overflowed for
    |exponent| > 38: `2.^400` hung the add-in in an endless loop. A double under CG50.
  - focus_graph.cc `hold()` read the CE keypad (0xF50000/0xF50010, `di`/`ei`): would fault on
    the SH4. Now gint's `keydown` (`cg50_kb_scan`/`cg50_kb_row`, platform/ce_gint.c). (STEPS only.)
  - ui_gfx.c `ui_scan_clear` read the CE LCD's current address (0xE3002C): `!CG50`.
  - main.cc: `remove_installer_vars` (eZ80 asm, TI-OS appvars) and crt0's `_atexit_functions`:
    CE only. `stack_reserve` (eZ80 asm) stays under `KHICAS_STACK` (0 here).
  - k_csdk.c `sdk_ti83` (TI-83 Premium CE keyboard via `os_GetSystemInfo`): 0 on the CG50.
- **Watch for:** new upstream code that relies on 24-bit ints or pointers (`<<1 == 0` tests,
  `>>23` sign tests, `-8388608`), on a 32-bit double (bit patterns, float-range loops), on CE
  hardware addresses (`0xD0xxxx`, `0xE30xxx`, `0xF0xxxx`, `0xF5xxxx`) or eZ80 `asm`.
- **Gap:** giac's new `stack_floor` ("Too many recursion levels" before the stack runs out) is
  set from the CE's stack area (main.cc `stack_floor()`); on the CG50 it is 4096, i.e. never
  hit. f(x):=1+x*f(x^2) may still overflow the stack here (untested).
- **Size:** see "What gets built" above.

## Build
```
export PATH="/opt/homebrew/opt/gnu-getopt/bin:/opt/homebrew/bin:$HOME/.local/bin:$PATH"
make -C cg50 -j10          # -> cg50/FlowCE.g3a (STEPS=1: the steps build, too big; LTO= : no LTO) ; ./summary.sh lists per-file errors after make -k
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
The OS refuses a .g3a over 2 MiB (emulator install.go: FUN_8002d1a4); the .g3a is the binary +
0x7000 header + 4, so ld's 2M `rom` region fitting is not enough. LTO is on since 2026-11-19
(sizes in "What gets built"). Next: drop unused giac parts, or move code/data out of the add-in.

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
