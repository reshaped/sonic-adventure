# Ports

The tree builds two ports beside the matching reconstruction: the Dreamcast port (`make dc`) and the PC game (`make pc`). Both compile non-matching C for fixes, new layouts and features the original game lacks; `make` never compiles that code. This document covers those sources and how the Dreamcast port builds and links them with GCC 16.2. [ENGINE.md](ENGINE.md) covers the engine and PC game.

GCC rounds `0.1F` where SHC truncates it, and the disc stores pointers as numbers where a fresh link needs symbols. Much of the port's work preserves the shipped game's behavior, though Dreamcast play floats need not match retail bit for bit ([Numbers](ENGINE.md#numbers)).

[README.md](README.md#build) gives commands and host requirements; [TOOLCHAIN.md](TOOLCHAIN.md) covers the matching build; [CONTRIBUTING.md](CONTRIBUTING.md) explains how to contribute.

- **Non-matching code:** [Switches](#switches), [What it keeps](#what-it-keeps), [Where the code lives](#where-the-code-lives).
- **Compiling:** [Build model](#build-model), [Toolchain](#toolchain), [Flags and warnings](#flags-and-warnings), [SHC's C under GCC](#shcs-c-under-gcc), [Floats](#floats), [Inline assembly](#inline-assembly), [SH4ZAM and the runtime](#sh4zam-and-the-runtime).
- **Linking:** [Content](#content), [Imports and the census](#imports-and-the-census), [Coordinated link](#coordinated-link), [Memory contract and disc](#memory-contract-and-disc).

## Switches

Where matching C won't do, guards keep non-matching code beside it using two build switches:

| Switch | Holds | Set by |
|---|---|---|
| `NONMATCHING` | GNU C for the ports, never compiled by SHC | `make dc`, the [native slice](ENGINE.md#native-game), and the host builds of `pace.c`, `present.c` with `fade.c`, `animal.c`, `save.c`, `port.c`, `texture.c`, `dma_kamui_lib.c` and [`easy.h`](engine/dc/sa1/easy.h) in `make engine-test` |
| `DREAMCAST` | SH-4 instructions, inline assembly and console-only extensions | SHC's builds and `make dc` |

SHC and clang-tidy compile the matching side (`NONMATCHING`'s `#else`; [`compile_flags.txt`](compile_flags.txt) defines neither switch). The native slice sets only `NONMATCHING`, omitting console-only `#ifdef DREAMCAST` code ([`njCos.c`](sdk/ninja/njCos.c), [`njtypes.h`](sdk/include/njtypes.h)), the nine `CONSOLE` guards in [`polygon.c`](src/collision/polygon.c) listed by [`marks.py`](engine/tools/marks.py), and Dreamcast-engine non-matching paths for Ninja 2D polygons, 2D/3D lines and easy models ([`native.mk`](engine/mk/native.mk)). An `AICAFLOW` build of `make dc` adds three of its own, `AICAFLOW_SOUND`, `AICAFLOW_ADX` and `SH4ZAM_SPLASH_ABSENT`, for the few sources whose code it changes ([`dc.mk`](dc.mk)).

**Guard rules:**

- **Syntax:** Test either switch with `#ifdef` and an optional `#else`—never `#ifndef`, `#if` or `#elif`. Put the port side first in `#ifdef NONMATCHING` ([`stdarg.h`](sdk/include/stdarg.h)); for matching-only code, leave the `#ifdef NONMATCHING` arm empty. [`tools/guards.py`](tools/guards.py) (run by `make lint`) enforces these rules and rejects `MATCHING`, `PORT`, `GCC`, `__clang__`, and any `#define`/`#undef` of either switch.
- **Granularity:** Guard the fewest whole declarations, statements or initializer rows, with no directive inside an expression. Guards may wrap just an `if`/`while`/`for`/`else if` header, or a function signature when both sides share a body ([`boulder_roll`](modules/stg07/boulder.c), [`search_tex_list`](sdk/ninja/njTexList.c)). When every C caller needs a replacement body, a guarded macro can rename the function at its declaration ([`polygon_find_sides`](src/collision/polygon.h)) and `#undef` it at the matching definition.
- **Comments and tooling:** Tags and comments outside a guard describe the matching side ([Hacks and bugs](TAGS.md#hacks-and-bugs)). Comments inside a guard say whether *this side* preserves a shipped result ([`ball_slide_along_walls`](src/player/player.c)) or fixes a bug ([`download_item_draw`](src/object/download.c)). Format, tag and guard checks read all sides; clang-tidy skips `DREAMCAST`. Guard SHC extensions rejected by GCC under `NONMATCHING` ([`kmsurfac_workaround_for_sh_lnk.c`](loader/sdk/kmsurfac_workaround_for_sh_lnk.c)).
- **Storage layout:** Define unbacked table storage under `#ifdef NONMATCHING` ([`texture_buffer`](src/main.c)), including any bytes read past it with a comment explaining what matching code writes there ([`tails_tail_face_normals`](src/player/tails.c)). Where the game reads multiple adjacent definitions as one object, combine them into one non-matching object ([`piece.c`](src/object/piece.c)), since GCC need not keep separate objects adjacent.

## What it keeps

- **The matching build:** `make` and `make check` don't read `dc.mk`, `config/gcc.mk`, `config/dreamcast.mk` or `build/dc/`, and never compile the `NONMATCHING` side of any guard.
- **Game behavior:** Guards replacing invalid reads state whether they repair the bug or preserve the shipped result. Tails' flight probe preserves the original reach test (no floor even when reaching only a `WORLD_HUGE` object; [`polygon.c`](src/collision/polygon.c)).
- **SHC evaluation order where it matters:** Source code spells SHC's grouping where C differs, the native slice's float pass handles fusion ([Floats](#floats)), and a guard preserves argument order in `gacha_robot.c`. No check verifies all other evaluation orders.

Even with every port feature disabled, non-matching builds differ in four ways:

- Some guards repair shipped bugs (for example, the sai's treads use their mesh UVs in [`sai.c`](src/enemy/sai.c)); others preserve shipped results by different means.
- SA1's model draws differ from `model.src` at 30 fps ([`src/draw/model.c`](src/draw/model.c), [model walk](engine/dc/sa1/model.c)); E-101 mkII's arm trails and blur copies use Ninja forms through that walk rather than `njDrawObject` / `njAction` ([`model.h`](src/draw/model.h)).
- `MOVIE.BIN`'s `BSG` and unzeroed bss tails in 17 events start zeroed rather than inheriting prior RAM contents.
- Unhandled exceptions/interrupts halt on the [crash screen](ENGINE.md#crash-screen) instead of entering Shinobi's default handler, and failed loads of required files halt both ports instead of continuing.

The collision index ([`polygon.c`](src/collision/polygon.c)), texture-search memo ([`njTexList.c`](sdk/ninja/njTexList.c)) and streaming DMA ([`mw_sdcs.c`](sdk/sofdec/mw_sdcs.c)) also stay active with features off, preserving the shipped searches' results and copied bytes.

## Where the code lives

Five game sources are purely non-matching: [`pace.c`](src/system/pace.c), [`port.c`](src/system/port.c), [`present.c`](src/system/present.c), [`skip.c`](src/event/skip.c) and [`model.c`](src/draw/model.c). [`NONMATCHING_C`](config/jp/compilers.mk) excludes them from SHC routes and [`config/dreamcast.mk`](config/dreamcast.mk) links them into `1ST_READ.BIN`. All other non-matching game code sits behind guards in shared sources.

- [`port.h`](src/system/port.h) (included by `ninja.h` and `frame.h` via guarded relative paths, and including [`dreamcast.h`](engine/dc/dreamcast.h)) declares toggles, curtain, wide window, 2D pivots, frame end, split frame, model shading and skip.
- [`chord.h`](src/system/chord.h) shares the chord, readout page, note and curtain count strictly among `port.c` and the Dreamcast and PC overlays.
- `present.c` owns split-frame pacing, records and replays; `pace.c` owns `frame_end` and per-frame mode queries; `port.c` owns toggles, chord, curtain count and `port_view_x`; [`wide.c`](engine/dc/wide.c) sets Dreamcast aspect. `port.o` links after original code/data and before the Dreamcast [overlay](engine/dc/overlay.c) so overlay growth doesn't shift it ([`kernel.txt`](config/jp/1st_read/kernel.txt)).

SHC, `make progress` and the matching build skip the five non-matching files. `make review`, `make format`, lint checks, import checks and the census all cover them (clang-tidy sees their empty matching sides).

## Build model

`make dc` compiles C and assembly with GCC 16.2 and GNU as into matching paths under `build/dc/`, using `build/shckit` to translate SHC assembly and omitting the [grafted donor](TOOLCHAIN.md#grafted-r10). [`config/dreamcast.mk`](config/dreamcast.mk) replaces selected `.src` files and inline assembly with SH4ZAM-backed C and adds Dreamcast engine sources ([`turn.c`](engine/dc/turn.c), [`xmtrx.c`](engine/dc/xmtrx.c), [`unfused.c`](engine/dc/unfused.c), [`sh4zam_splash.c`](engine/dc/sh4zam_splash.c), [`overlay.c`](engine/dc/overlay.c), [`owner.c`](engine/dc/owner.c), [`crash.c`](engine/dc/crash.c), [`wide.c`](engine/dc/wide.c)). SH4ZAM's SH-4 backend archives into `build/dc/sh4zam/libsh4zam.a`, and [`divide.s`](engine/dc/divide.s) into `build/dc/engine/dc/libdivide.a`. **Image**, **route**, **object** and **`gen/` range** keep their [matching-build meanings](TOOLCHAIN.md#build-model).

The **float pass** reproduces SHC's float constants, initializers and fusion; `make dc` runs it only on each image's **content** (all `gen/` disc data emitted as one C file with symbolic RAM pointers; see [Floats](#floats)).

From source to disc:

1. GCC compiles game, port and SH4ZAM C without the float pass. [`tools/inline.py`](tools/inline.py) splits inline assembly, [`tools/tags.py`](tools/tags.py) checks ABI contracts, [`floats.py`](tools/floats.py) checks assembly constants, and `build/shckit` translates assembly for GNU as (SH4ZAM assembly feeds GNU as directly). `ar` builds `libsh4zam.a` and `libdivide.a`.
2. [`tools/content.py`](tools/content.py) generates `build/gen/IMAGE/content.c` using [`tools/stages.py`](tools/stages.py) for stage-loaded images; GCC compiles it after the float pass, GNU ld checks it at original addresses, and `cmp` verifies exact disc bytes.
3. [`tools/imports.py`](tools/imports.py) validates cross-image imports and [`tools/census.py`](tools/census.py) validates address classifications in `config/jp/1st_read/census.txt` ([Imports and the census](#imports-and-the-census)).
4. The **coordinated link** resolves cross-image imports: [`tools/spec.py`](tools/spec.py) writes the spec, [`tools/ld.py`](tools/ld.py) links, and [`tools/verify.py`](tools/verify.py) checks bindings and DWARF types via [`tools/decls.py`](tools/decls.py) and [`tools/dwarf.py`](tools/dwarf.py) (sharing [`tools/gcclink.py`](tools/gcclink.py) and [`tools/elf.py`](tools/elf.py)).
5. [`tools/publish.py`](tools/publish.py) writes images under `build/dc/`, validates RAM bounds via [`tools/memory.py`](tools/memory.py) ([Memory contract and disc](#memory-contract-and-disc)), and writes `build/dc/manifest.txt` ([`tools/manifest.py`](tools/manifest.py)) with SHA-256 hashes of toolchain binaries, `build/prskit`, spec, inputs, link objects and outputs.
6. `make dc-disc` runs [`tools/disc.py`](tools/disc.py) to patch binaries from the manifest onto the original `.gdi` tracks under `build/dc/disc/`.

**Command-keyed rebuilds and receipts.** Objects, checks, links, `build/reads/` logs, `build/gen/` generators and vendored tools (`build/tools/host.cmd`) record their build commands in `.cmd` files, rebuilding on flag changes without rebuilding on makefile comment edits. Stub includes (`build/stub/`) and `orig/` `config/jp/SHA256SUMS` checks keep no `.cmd` record and require removing outputs to re-run command edits.

Linking deletes any previous manifest and disc at the start, so an earlier failure may leave stale outputs; check `make dc`'s exit status rather than file presence. `make accept` ties built files to a verified commit, checked with `sed -n 's/^sum *//p' build/accept.txt | sha256sum -c -` ([Checks](CONTRIBUTING.md#checks)).

## Toolchain

With the default `SH_ELF=tools/sh-elf`, make downloads binutils 2.47, GCC 16.2.0, GMP, MPFR and MPC, verifies [`tools/SHA256SUMS`](tools/SHA256SUMS), and builds a little-endian, single-precision SH-4 compiler and libgcc with `--enable-lto` and `--enable-plugins`. The build aborts without installing unless it produces `lto1`, `lto-wrapper`, `collect2` and `liblto_plugin.so`.

`tools/sh-elf/request.txt` records inputs, hashes, `uname -sm`, `CURDIR` (not an absolute checkout path) and configure flags (`--without-zstd`, `--enable-deterministic-archives`, `--with-debug-prefix-map`). A missing or mismatched receipt (including a different `uname -sm`) halts the build until the directory is removed and rebuilt. Separate checkouts on the same host can produce identical toolchains and receipts.

An external `SH_ELF` must provide `sh-elf-gcc`, `sh-elf-as`, `sh-elf-ld`, `sh-elf-ar`, single instances of `cc1`, `lto1`, `lto-wrapper`, `collect2`, `liblto_plugin.so`, `libgcc.a` and GCC headers, plus `sh-elf-objcopy` and `sh-elf-objdump` for `make test`. Make does not check its version, but only GCC 16.2.0 is tested and the float pass depends on it.

## Flags and warnings

[`config/gcc.mk`](config/gcc.mk) sets `GCCFLAGS` per route with per-object overrides. Most C compiles at `-Os`; profiled hot code (`GCC_HOT`) uses `-O2`. The model walk uses `-O3` with loop unswitching and path splitting disabled so code expansion doesn't overflow the instruction cache.

For `make dc`, `-optimize=0` is the only SHC flag mirrored into GCC options (the native float pass also reads `-fpu=single`, `-double=float` and `-aggressive=2`). Changes to those flags in [`config/jp/compilers.mk`](config/jp/compilers.mk) must update affected GCC objects. All GCC and GNU as warnings are errors. GCC ignores `#pragma inline` and `#pragma section`; [`test_make_dc.py`](tests/test_make_dc.py) rejects any other unknown pragma in game C.

## SHC's C under GCC

Prefer clearer C on the matching side when SHC emits identical bytes; otherwise guard non-matching code ([Switches](#switches)). Dreamcast-only code lives behind a guard, in a guarded header like [`ninja_zam.h`](sdk/include/ninja_zam.h), or under `engine/dc/`.

Port C compiles as GNU C17 (rather than SHC's C89), allowing declarations in `for` headers ([`sa1/sprite.c`](engine/dc/sa1/sprite.c)). Added/replaced sources under [`config/dreamcast.mk`](config/dreamcast.mk) use `GCCFLAGS`, follow the port's float rules ([Floats](#floats)), and search `sdk/include`, `src` and the root (adding `engine/include`, `engine/sa1` or `engine/dc` per object in [`config/gcc.mk`](config/gcc.mk)). Guard unreferenced statics kept for tables or memory contracts with `__attribute__((used))` ([`head.h`](events/shared/head.h)).

**Extended `asm` rules (`tools/asms.py`).** Every port-written GNU `asm` must accurately disclose its effects so GCC schedules safely around it; `make lint` runs [`tools/asms.py`](tools/asms.py) to enforce:

- **`volatile`:** Required on output-bearing statements that touch state GCC cannot see (`XMTRX`, FPU mode, system registers, caches, store queues, `TAS.B` or calls), and forbidden when touching none (e.g. [`zam_vec4_dot_palette_pairs`](engine/dc/batch.h)). `PREF` for cache prefetch, `MOVCA.L` and balanced `FSCHG` pairs don't require it; a store-queue `PREF` after stores does ([`njModelS.c`](sdk/ninja/njModelS.c)), though the checker cannot distinguish a prefetch from a queue send filled outside the `asm`. `asm goto` is implicitly `volatile`.
- **Registers and operands:** Every named register must be an operand or clobber; clobbers must be written before any read. Register variables (`zam_vec4_dot_any_above`) and single-register constraints (`z` for `R0`) satisfy operand naming. Write-only outputs (no `+` or input tie) must be written on at least one path. Implicit instruction effects are tracked: multiplies clobber `MACH`/`MACL`, calls clobber `PR` and `T`, and compares/tests clobber `T`.
- **Memory:** Use `"memory"` for memory no operand can bound (callees, traps such as [`assert`](sdk/include/assert.h), locks, store queues, cache lines, or computed/GBR addresses). Otherwise name memory operands directly (`zam_vec4_dot_palette_pairs` colors, `zam_vec4_dot_any_above` unbounded array). An empty `asm` with `"memory"` is allowed as a barrier.
- **Macros and notes:** Macros supplying template, qualifier, constraint, clobber or trailing operand parts fail lint. Clobbering more than 8 float registers or using more than 4 moves per non-move instruction around `FIPR` prints a note (`FIPR` and `FTRV` require full vector registers).

Exceptions are listed in [`config/asms.txt`](config/asms.txt)—for example `set_imask` keeping `"memory"` as a mask barrier, and store-queue sends in [`njModelS.c`](sdk/ninja/njModelS.c) and [`sprite.h`](engine/dc/sa1/sprite.h) omitting memory operands because C never reads the store-queue area. Each row answers only its specific finding in one function; unused rows fail lint.

## Floats

**Fast-math and comparisons.** Dreamcast port floats may differ from retail ([Numbers](ENGINE.md#numbers)). SHC truncates decimal float constants toward zero (`0.1F` is `0x3dcccccc`; `1.0F / 6.0F` in `e102_actions` is `0x3e2aaaaa`), whereas GCC rounds to nearest (`0x3dcccccd`, `0x3e2aaaab`). `make dc` compiles game C, LTO and SH4ZAM with `-ffast-math -ffp-contract=fast -mno-ieee` ([`GCC_AS_SHC`](config/gcc.mk)), allowing constant folding to nearest, reassociation and `FMAC` contraction.

Under `-ffast-math -mno-ieee`, `<=`, `>=` and negated comparisons such as `!(a > b)` compile directly to `FCMP/GT` without `__unordsf2`, preserving SHC's NaN behavior. Because `-ffast-math` implies `-ffinite-math-only` and `-fno-signed-zeros`, port and runtime code tests NaN, infinity and `-0.0F` via bit patterns in [`float_bits.h`](sdk/include/float_bits.h) (see [`pose_cut`](src/system/present.c), [`path_axis_position`](src/path/curve.c), `asinf`, `acosf`, `atan2f`).

**Unfused products.** Under `FMAC`, a difference of equal products leaves one rounding error instead of `0` (for example in a parallel cross product). Where collision or Ninja plane checks test such a difference for zero, each product rounds separately: `polygon_normal_unfused` in [`unfused.c`](engine/dc/unfused.c) compiles outside LTO with `GCC_UNFUSED` (`-fno-fast-math -ffp-contract=off`), and [`njIsParalellPL2PL`](sdk/ninja/njIsParalellPL2PL.c), [`njIsParalellL2PL`](sdk/ninja/njIsParalellL2PL.c), [`njDistanceL2PL`](sdk/ninja/njDistanceL2PL.c) and [`njDistanceP2PL`](sdk/ninja/njDistanceP2PL.c) wrap products with `shz_opaquef`. `njOuterProduct` still fuses via `shz_vec3_cross`, so `njOuterProduct(...) == 0.0F` can differ on parallel vectors.

**Exact disc content and native float pass.** Both the matching build and `make dc`'s image [content](#content) reproduce disc bytes exactly. For content and the native slice's C, [`tools/floats.py`](tools/floats.py) rewrites preprocessed `.i` literals to SHC's hex values (e.g. `0x1.999998p-4F` for `0.1F`) and emits SHC static initializers according to each source's release and flags, leaving SH4ZAM headers untouched:

- **Grouping:** SHC folds constant runs within `*` or `+`/`-` chains and applies them last; sources spell SHC's grouping where C differs ([`race_rival_init`](modules/al_race/race_rival.c), [`path_curve_sample`](src/path/curve.c)). The pass cannot detect every new grouping difference.
- **Division:** Under `-aggressive=2`, the pass refuses division of a nonconstant by a constant whose reciprocal is not exactly representable as a normal float.
- **Fusion:** The pass models R26/R32 `FMAC` rules ([`tools/float_fuse.py`](tools/float_fuse.py); R10 never fuses). The native slice compiles R26/R32 with `-ffp-contract=on` and other C with `off`, blocking unwanted fusions and rewriting additions SHC fuses (e.g. `board_fixed_view`) without altering lvalues or memory accesses.
- **Assembly:** `floats.py --assembly` rejects `.FDATA.S` literals near a rounding tie where asmsh and GNU as can disagree.

## Inline assembly

[`tools/inline.py`](tools/inline.py) strips inline assembly from C sources (omitting non-matching-hidden blocks), emits inline bodies and `#pragma asm` blocks separately, and re-includes shckit's GNU-as translation via file-scope `asm` ([translate.md](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/translate.md)).

Because GCC does not understand `@asm abi` contracts or host-register assumptions in inline bodies, `tools/tags.py --abi` rejects unsafe functions and bodies unless listed under `CONTRACTS` in [`config/gcc.mk`](config/gcc.mk) with an explanation of how GCC satisfies the contract (or never calls it). Passing is not proof of call safety. Standalone `.src` files likewise pass through `tags.py --abi` and `floats.py --assembly` before shckit translation.

## SH4ZAM and the runtime

**Pin and policy.** Make fetches [SH4ZAM at `1707a39`](https://github.com/gyrovorbis/sh4zam/tree/1707a39701429066c6eb5787d2dbe6670be27cb6) (v0.11.0 plus YZX Euler rotations, `shz_fipr()`, `shz_vec3_dot3` stale-`FR3` fix, and scalar/complex FMA optimizations), verified against `tools/SHA256SUMS` while preserving timestamps on unchanged files. SH4ZAM's C builds under `GCC_SH4ZAM_FLAGS` (`-ffast-math -ffp-contract=fast -mno-ieee`) without `-fpack-struct=4` or the float pass.

Use SH4ZAM wherever it provides a fitting routine; don't replace it with custom code unless a hardware benchmark or link-size constraint justifies it. Approximations are allowed in play and rendering code when accuracy and preconditions hold ([Numbers](ENGINE.md#numbers)), with error bounds and consumers documented. Raise missing routines upstream.

**Where SH4ZAM is used:**

- **Ninja and kernels:** [`ninja_zam.h`](sdk/include/ninja_zam.h) provides matrix-stack, transform, vector, trigonometry and `zam_vec3_turn_*` / `zam_vec3_place_*` / `zam_xmtrx_transform_points` helpers (including [`engine/dc/turn.h`](engine/dc/turn.h) and [`engine/dc/xmtrx.h`](engine/dc/xmtrx.h) directly for a single prototype source). [`engine/dc/turn.c`](engine/dc/turn.c) and [`engine/dc/xmtrx.c`](engine/dc/xmtrx.c) implement push-free XMTRX kernels; [`tools/windows.py`](tools/windows.py) (`--check`, run by `make lint`) checks every guarded turn/place window in `src/` and `modules/` (`#ifdef NONMATCHING` kernel call, `#else` push-to-pop window, `#endif`, braced when controlled by `if`/`else`/loops). [`engine/dc/ninja/`](engine/dc/ninja) holds the remaining matrix, camera (`njSetCamera`, `njPointCameraInterest`), `njFraction` and vector routines.
- **Direct SH-4 intrinsics and `FIPR`:** [`ninja_zam.h`](sdk/include/ninja_zam.h) calls SH4ZAM's SH-4 backend directly for `FSRRA`, `FSCA` and `FSQRT` (`shz_sqrtf_sh4`), avoiding `__builtin_constant_p` folding/inlining differences that would add 692 bytes across seven images. [`gcc.mk`](config/gcc.mk) defines `SHZ_SH4_DOT_FIPR` (a private SH4ZAM macro) for both game code and SH4ZAM so dots and squared lengths emit `FIPR`. Without it, `ground_find_first_floor` ([`ground.c`](src/collision/ground.c)) triggers an uninitialized warning on `unset`, 1ST_READ `.text` grows by 12,544 bytes (after `make dc-order` moves two warm rows; 190 functions grow by 3,194 bytes, 42 shrink by 692, ending 2,192 bytes short of `.rodata`), and 27 overlays grow by 1,344 bytes total.
- **Memory copies and fills:** SH4ZAM backs `memcpy`, `memset`, `njMemCopy`, `fill_bytes`, `njMemCopy4` (`shz_memcpy4`, writing `MOV.L` only so `njSetPaletteData` writes palette registers safely), and copies/clears across SEGA's filesystem, VMU, flash, Maple, ADX and movie code (`shz_memcpy4`/`2`/`1` preserve access widths; directory copies use `memcpy`; zero and `0xff` fills use `memset`). `memcpy` and `memset` dispatch to SH4ZAM only inside system RAM ([`zam_in_system_ram`](sdk/include/zam.h)) and, for `memcpy`, only when non-overlapping; elsewhere they copy bytes at shipped widths. In system RAM, `memcpy` sends 4-byte-source-aligned blocks of ≥256 bytes to `shz_memcpy` (`MOVCA.L` + four-line `_shz_memcpy128_sh4_`, saving floats/XMTRX via `R15` and using up to 95 bytes of stack), and shorter blocks copy 4/2/1 bytes by alignment.

**`XMTRX`, FPU banks and alignment:**

- **Preserving `XMTRX`:** Ninja functions operating on a memory matrix leave `XMTRX` unchanged; routines that clobber `XMTRX` save and restore it to an aligned local (e.g. `multiply_into` in [`njMultiMatrix.c`](engine/dc/ninja/njMultiMatrix.c), `view_move` in [`present.c`](src/system/present.c)).
- **Bank flips (`FPSCR.FR`):** SH4ZAM's XMTRX multiplies and multi-axis/axis rotations end in `FRCHG`, flipping `FPSCR.FR`. Because GCC doesn't track banks ([`machine.h`](sdk/include/machine.h)), `njMultiMatrix`, `njRotateXYZ`/`njRotateZXY` (`m == NULL`, nonzero angle) and `njRotate` (nonzero axis) return with `FR` flipped. Kamui callbacks ([`kamui.h`](sdk/include/kamui.h)) and `longjmp` ([`setjmp.h`](sdk/include/setjmp.h)) expect `FR` preserved; no Kamui callback, Shinobi interrupt handler or [`rfiber.c`](sdk/shinobi/rfiber.c) fiber calls those functions, and `rfExecFiberServer` restores the scheduler's `FR` on resume.
- **Alignment:** Paired loads/stores (`shz_mat4x4_t`) require 8-byte alignment, and `shz_xmtrx_store_aligned32_4x4` requires 32-byte alignment. `njSetMatrix`, `njGetMatrix`, `njMultiMatrix`, `njPushMatrix` and `njRotate` use unaligned entries (4-byte aligned) for caller matrices; helpers passing `shz_mat4x4_t` (`njTranslate`, `njCalcPoint`, split-frame `shz_mat4x4_copy`) assert 8-byte alignment. `njPushMatrix` claims each 64-byte stack slot's two cache lines with `MOVCA.L` and asserts 32-byte alignment ([`matrix_stack`](src/main.c) is 32-byte aligned, and resets/pushes/pops/restores move in whole slots). `-fpack-struct=4` preserves SHC's struct packing, with `pack(8)` for `NJS_VIEW` and `NJS_LIGHT` ([`njtypes.h`](sdk/include/njtypes.h)).

**Numerical domain contracts:**

- **`njInvertMatrix`** ([`njInvertMatrix.c`](engine/dc/ninja/njInvertMatrix.c)): Uses SH4ZAM's block-triangular inverse on a copy, assuming `m[3] == m[7] == m[11] == 0` (traps in debug builds otherwise; `shz_mat4x4_inverse` lives in `libsh4zam.a`, compiled without `-fpack-struct=4`, which [`decls.py`](tools/decls.py) rejects). Because it computes `1/det` via `FSRRA(det²)`, determinants below `2^-63` fill with `3.4e38` and return `FALSE` (retail checks `det == 0`), and determinants past `2^64` produce wrong inverses.
- **`FSRRA` reciprocals and divisions:** `shz_divf_fsrra` computes `n / |d|` (positive divisors only). Both `shz_divf_fsrra` and `shz_divf` square `d`, requiring `2^-63 ≤ |d| ≤ 2^64` (below flushes to 0 → Inf/NaN; above clamps under round-to-zero → `2^-64` too large). Ninja line/plane distances use `shz_divf_fsrra` (valid for vector lengths `2^-31.5` to `2^32`); `njDistanceL2PL` keeps `FDIV` for near-parallel slopes. Drawers use `FSRRA` for positive screen scales, sprite view `z`, screen edge lengths and line sides; game code adds four explicit per-frame sites ([`draw_in_view`](src/draw/model.c), [`pose_action`](src/draw/pose.c), Tails' point normals, lost-ring shadows), and `-ffast-math -mfsrra` lets GCC emit `FSRRA` for `x / sqrtf(y)`. Tile-accelerator `1/z` keeps `FDIV` ([`batch.h`](engine/dc/batch.h)) so coplanar draws keep identical depth.
- **Trigonometry (`atan2f`, `asinf`, `acosf`):** `atan2f` and `atan2` use SH4ZAM's 7-term arctangent (`SHZ_ATAN2F_TERMS` in [`gcc.mk`](config/gcc.mk), within `1.0e-6` rad); `asinf`/`acosf` are within `8e-6` rad; [`angle_arc_tan2`](engine/dc/math.c) rounds `atan2f` instead of interpolating `math.src`'s table. Because `shz_atan2f` squares `|x| + |y|`, `atan2f` rescales sums below `2^-58` or ≥`2^58` by a power of two, preserves `y`'s sign bit for `(-0, -1)`, and maps finite/infinite pairs to axis angles. Unlike retail's NaN results, these return `0` for `(0, 0)`, diagonal angles for two infinities, and range endpoints for `|x| > 1`; none sets `errno` (unread).

**Integer division wrappers (`divide.s`).** GCC compiles 32-bit integer division to libgcc `__sdivsi3_i4i` / `__udivsi3_i4i` and computes remainders as `x - x / y * y`. On a zero divisor, libgcc performs a misaligned table load and triggers an address error, whereas SHC returns `0` for both.

Each image links with `ld --wrap` (`WRAPPED` in [`gcclink.py`](tools/gcclink.py)) to route calls through 40-byte wrappers in [`divide.s`](engine/dc/divide.s) (affecting 125 of 254 images; +5 instructions on nonzero divisors; clobbering only `R0`, `R1` and `T` per GCC's special register contract). Wrappers return `0` for `x / 0` and `x` for `x % 0`, so remainders that can divide by zero still need a C guard returning `0` ([`e101_mk2.c`](modules/b_e101_r/e101_mk2.c); unchecked by lint; division guards like [`egg_walker_blast_create`](modules/b_egm2/blast.c) match the wrapper).

**ADX decoding (`AICAFLOW`).** `make dc AICAFLOW=/path/to/AICAflow` decodes stereo ADX in [AICAflow](https://github.com/dfchil/AICAflow)'s SH-4 assembly (`driver/sh4/src/adx_sh4.s`), where both outputs start on a cache line, as the game's do; the C decodes otherwise, and in a build without `AICAFLOW`, which no command of the setting changes. [`ADXPD_ExecHndl`](sdk/sofdec/adx_xpnd.c) then calls [`adx_decode_ste_aicaflow`](sdk/sofdec/adx_dcda.c) in `ADX_DecodeSteFloat`'s place, which makes the choice. `ADX_DecodeSteFloat` itself is the same in every build: it is a warm row of [`kernel.txt`](config/jp/1st_read/kernel.txt), and compiled with the choice inside it, it outgrew its place and the link stopped. [`dc.mk`](dc.mk) defines `AICAFLOW_ADX` for those two sources alone and assembles the kernel into `libdivide.a`. The kernel's sums are a `FMUL` and two `FMAC`s in the order GCC gives the C's under `-ffp-contract=fast`, so both give the same samples and history; [`test_adx_decode.py`](tests/test_adx_decode.py), given `AICAFLOW`, runs them beside each other in the SH-4 model, and holds `ADX_DecodeSteFloat` to one size with and without the setting. Mono ADX decodes in integers ([`adx_dcd2.c`](sdk/sofdec/adx_dcd2.c)) and stays in C. It has played on a console with the sound on AICAflow below.

**Sound on AICAflow (`AICAFLOW`).** The same setting replaces Sega's sound driver: AICAflow's firmware runs the sound processor, and everything the game plays goes through AICAflow's SH-4 library, which needs its main from a5f9bf8 on: the G2 lock the layer gives it, 32-byte and shorter commands (firmware ABI 16), and streams that read the sound processor's clock once in 64 ms, as `dc.mk` asks. [`aicaflow_shinobi.c`](engine/dc/aicaflow/aicaflow_shinobi.c) and [`aicaflow_sound.c`](engine/dc/aicaflow/aicaflow_sound.c) stand in for Shinobi's sound library (`sdk/shinobi/sd_*.c`, which such a build compiles to nothing by [`absent.c`](engine/dc/aicaflow/absent.c)): the driver's start, the banks, the ports and the calls the game makes each frame. [`mw_afx.c`](engine/dc/aicaflow/mw_afx.c) has the middleware's sound ports over AICAflow's streams in [`mw_sdcs.c`](sdk/sofdec/mw_sdcs.c)'s place, for ADX's music and voices and the movies' sound tracks. [`sfx.c`](engine/dc/aicaflow/sfx.c) plays the effect banks' programs and sequences as the driver did, and [`fx.c`](engine/dc/aicaflow/fx.c) installs the bank's DSP program as an AICAflow scene, changes its reverb level in place and moves the four QSound channels. [`splash.c`](engine/dc/aicaflow/splash.c) shows AICAflow's splash among the logos; it, SH4ZAM's splash and the runtime's exp and pow (`engine/dc/aicaflow/runtime/`) are ADVERTISE's, since the main executable has no room for them. `lib/` names the sources of AICAflow's library the images compile from the checkout, and [`imports.txt`](engine/dc/aicaflow/imports.txt) the symbols that cross images in such a build alone. The firmware goes on the disc as `SONICADV/MASARU.DRV`, which the game reads as it read Sega's driver, with the 32 QSound positions' coefficients behind it: [`qsound.py`](tools/qsound.py) takes them from the original driver at build time and checks them by their hash, so none of the driver is in the tree. `AICAFLOW_REPORT=1` prints the sound's counts on kos-tool's console, and `AICAFLOW_SFX_ONLY=1` silences music and voices. It builds Japan's disc alone: make stops an `AICAFLOW` build of another region, whose Sofdec rotates its rings by `mwSndAdjustBuf` and its kin ([`mw_rna.c`](sdk/sofdec/mw_rna.c)), which `mw_afx.c` has none of. On a console the logos, both opening movies, the title and the demos play with their sound, and a recording of the movies' sound tracks and the title music follows the references as closely as one of the original disc does; a movie skipped with Start, the other movies and the cast list are not yet heard.

**Verification (`test_zam.py` and `test_sh4.py`).** [`test_zam.py`](tests/test_zam.py) blocks SH4ZAM entries with open upstream defects, coarse approximations, unannotated XMTRX clobbers, unguarded IEEE builtins/infinity compares (enforcing `float_bits.h`), uninitialized overlay `.bss` caches and missing alignment traps. [`test_sh4.py`](tests/test_sh4.py) runs retail and `make dc` functions side by side in [`sh4.py`](tests/sh4.py) (console play math + [`sh4_fpu_approx.h`](engine/numeric/sh4_fpu_approx.h) under game `FPSCR`), verifying exact register/FPSCR/XMTRX/memory preservation and tolerances (changes to play code must add runs here):

| Tested routines | Tolerance vs. retail disc |
|---|---|
| `njMultiMatrix`, `njSetMatrix`, `njUnitMatrix`, `njRotateX`/`Y`/`Z` | Exact bits |
| `njRotateXYZ`, `njRotateZXY`, `njInvertMatrix` | Within `2^-18` of largest row magnitude |
| `njRotate` | Within `2^-17` of largest row magnitude |
| `atan2f`, `atan2` / `asinf`, `acosf` / `angle_arc_tan2` | `2e-6` rad / `1e-5` rad / 1 angle unit |
| `math.src`, `mesh.src`, Ninja dots, crosses, lengths, units | Within `2^-20` of product sums or length/unit size |
| Ninja distances, plane normals / nearest points, crossings / sphere test | `2^-20` / `2^-18` / exact when reach differs from distance by ≥`2^-16` |
| `draw_in_view` | Exact when projected edges lie ≥`2^-12` of center distance from clip |
| `model_calc_point_normals` | Within `2^-20` of largest component; NaNs match |
| `pose_action` | Node matrices within `2^-11` of largest row magnitude (truncated `Angle` ±1 unit) |
| `memcpy`, `njMemCopy`, `njMemCopy2`, `njMemCopy4`, `fill_bytes` | Exact bytes (`memcpy` ≤2 calls; byte copies outside RAM or on overlap) |
| Integer division wrappers vs. `__divls` / `__divlu` | Exact quotients (`0` for divisor `0`) |

## Content

`make dc` skips the original `gen/` C files (which hard-code addresses) and instead generates relocatable image content via [`tools/content.py`](tools/content.py) from `config/<region>/<image>/data.txt` ([Generated ranges](TOOLCHAIN.md#generated-ranges)). Words become pointers only with typed or `vouched` evidence; untyped RAM words outside strings fail, and pointers resolve to symbols, source-declared string copies, or link errors (other values, including null, stay numeric). `1ST_READ.BIN` content names other images only through `path_lists` keys identifying stage-loaded images.

Each definition compiles in its own section. GNU ld first links content at retail addresses so `cmp` verifies exact disc bytes, then the coordinated link resolves pointers while keeping definitions in image order so out-of-bounds reads meet the same adjacent bytes. Grouped arrays must stay whole in both `data.txt` ([`missile.c`](modules/stg04/missile.c)) and source definitions ([`object_textures.c`](modules/minicart/object_textures.c)).

## Imports and the census

An **import** is a symbol one image takes from another. [`tools/imports.py`](tools/imports.py) validates uses and definitions separately:

- **`--uses` (`make dc`, `make dc-check`; no disc or SHC):** Every `1ST_READ.BIN` reference (on either side of a guard) must be covered by stages whose loader loads the provider (via tables, never stage-number checks) or by [`config/jp/1st_read/uses.txt`](config/jp/1st_read/uses.txt); missing, unused or out-of-`splits.txt` imports fail.
- **`--definitions` (`make check`):** Each provider's SHC/asmsh or stub object must define the imported name at its recorded address (generated ranges and unplaced addresses aren't checked here).

**The census (`tools/census.py`)** classifies address-looking literals as `anchor` (fixed), `placed` (moves with link) or `data` (not an address). Unclassified numbers fail in `1ST_READ.BIN` (when pointing past the image in RAM) and in any image's non-matching code (when matching any table-named address); `--disc` also checks motion files for unrelocated `1ST_READ.BIN` addresses. Host compiler include logs live under `build/reads/` (disc-free). `make dc-check` checks `1ST_READ.BIN` sources/tables; `make dc` adds generated data, motion files and all non-matching code ([Checks](CONTRIBUTING.md#checks)).

## Coordinated link

Each image links at its table base in relink object order. Fixed-offset records (such as an event's head) open their images; `ADVERTISE`'s `DEND` and `STG08`'s fish models close theirs.

**Section alignment (16 KB operand cache).** By default, code-bearing images align nonempty `.rodata`, `.data` and `.bss` to 16 KB (`DC_STARTS` in [`config/dreamcast.mk`](config/dreamcast.mk)) so growth in earlier code or sections doesn't change the aligned base's operand-cache set (address bits 5–13):

- Aligned `.data` links content first so other objects don't shift models; aligned `.rodata` links strings last so new strings don't shift tables.
- If `data` rows open an aligned section, the remainder starts on a 16 KB boundary. Shifting those rows away from literal-pool sets doesn't change the remainder's starting set.
- [`task.c`](src/system/task.c) aligns the heap to 16 KB; [`model.c`](src/draw/model.c) places draw scratch on set 0 so the first 8 KiB (up to 256 points) stay disjoint from palettes 0–3 in sets 256–511.
- `starts` in an image's `kernel.txt` selects sections to align; `packed` disables it (e.g. [`EV0034`](config/jp/ev0034/kernel.txt) lacks load-area room). If an image outgrows its load area, the build fails and reports the byte budgets. Growing a datum can still shift later objects in the same output section.

**Kernel windows and warm placement.** `1ST_READ.BIN` opens with draw kernels from [`config/jp/1st_read/kernel.txt`](config/jp/1st_read/kernel.txt): five kernels occupy disjoint sets of the 8 KB instruction cache, while other kernels hold object walks, collision sweep, land cull, near clip and sprites with cooler code between. Each owns a cache-line window with growth room; outgrowing a window or self-colliding in a set fails unless allowed by an `over` row. `STG01`'s [`kernel.txt`](config/jp/stg01/kernel.txt) similarly places pier pieces and the orca rock alongside `1ST_READ.BIN`'s draw code; live images' kernels cannot share sets without an `over` row. [`model.c`](src/draw/model.c) places `bake_entries` and `draw_colors` in 16 KB-aligned `.bss.sa1_live_colors` so palettes 0–3 and `draw_unlit_offsets` occupy operand-cache sets 256–511, disjoint from the primary draw kernels' literal pools (sets 5–254) and from the first 8 KiB of draw scratch (sets 0–255).

`warm` rows place hot functions after kernel windows at positions chosen by [`tools/order.py`](tools/order.py) from [`heat.txt`](config/jp/1st_read/heat.txt) (profiled at Emerald Coast start, Windy Valley four rings and Sky Deck act 3) and recorded in [`order.txt`](config/jp/1st_read/order.txt). The link checks `order.txt` bounds without rerunning the cache-set search. If a warm row outgrows its slot, `make dc-order` moves only the overflowing rows. For a full search, use `make dc-order SEARCH=1`; to pack the rows end to end, use `make dc-order PACK=1`. Measure after a full search or a packed layout. A `window warm` row reserves growth room so warm changes don't shift later code.

**Literal-pool cache-set shifting.** In `1ST_READ.BIN`, `.rodata` and `.bss` start on 16 KB boundaries and `data` rows put draw-used Ninja globals first in `.bss`. For each kernel literal pointing into those `data` rows or last data, the link tracks cache lines within 64 bytes of the target. For objects larger than 256 bytes, it tracks only the target's line. It chooses the smallest cache-line shift for each movable row that avoids literal-pool sets, except where `over` permits overlap, and checks again after alignment. This protects direct named accesses, not indirect pointer chases.

**Last and cold placement.** Functions marked `LINKED_LAST` and data marked `LINKED_LAST_DATA` ([`port.h`](src/system/port.h)) sit after regular code/data; `last` rows fix source order there. `cold` rows move a source's code, data, strings and bss past `last` placements—[`overlay.c`](engine/dc/overlay.c) and [`owner.c`](engine/dc/owner.c) are cold, in that order, to keep readout edits from moving hot code or data.

**Symbol binding and two-pass link.** Undefined symbols bind to the first applicable provider: an imports-table row ([`config/imports.txt`](config/imports.txt) for non-derived providers like `skip_owed` in [`skip.c`](src/event/skip.c)), a memory-contract anchor, or a concurrently live image defining the name in its span (except during a [hand-off](TOOLCHAIN.md#image-tables)). If any names remain unbound, the link fails and lists them in `build/dc/link/unbound.txt`.

[`tools/ld.py`](tools/ld.py) links every image twice—first to establish layout and exported addresses, then to reproduce that exact layout (`STARTOF`/`SIZEOF` included). [`tools/verify.py`](tools/verify.py) checks bindings, anchors, archive members and DWARF types/alignments against definitions ([`config/declarations.txt`](config/declarations.txt) lists exceptions; guards repair mismatched retail declarations like `ground_below_int`).

## Memory contract and disc

[`tools/memory.py`](tools/memory.py) derives RAM owners from fixed areas (`loader.h` work area, `ADVERTISE` backup, Zero and E-101 mkII banks) and loader concurrency. It rejects out-of-RAM images, concurrent overlaps, PRS streams exceeding work-area bounds, and event bss extending past the loaded file and the bytes `event_load` zeroes after it. [`tools/publish.py`](tools/publish.py) additionally checks that `_INITSCT` zeroes exactly the bss range in `1ST_READ.BIN` and `LOADER.BIN`, and that `MOVIE.BIN`'s `PSGSFD` sections match `MPV_Init`.

After a land loads, the collision index borrows up to 32 KB from `syMalloc`'s largest free block and releases that space before the next land read. Kamui's vertex buffer and the land file allocate from the same heap at other times. The index builder runs as Kamui's wait callback; only the movie player otherwise replaces it, between stages ([`polygon.c`](src/collision/polygon.c)).

[`tools/disc.py`](tools/disc.py) rejects missing images or hash mismatches against the manifest. `1ST_READ.BIN` keeps its retail last sector and cannot exceed its original sector count. If it occupies fewer sectors, it starts later. Other files keep their first sector unless they grow. The builder places files that must move in path order, each in the first free range that fits. If path order fails, it tries the largest files first on the original map. This leaves room for `MOVIE.BIN` on the European disc, where only one free range can hold it. The builder enforces the memory contract and disc map, reads back every replaced file, and publishes `build/dc/disc/` only after all checks pass.
