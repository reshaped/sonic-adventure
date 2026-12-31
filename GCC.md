# The GCC build

[`make dc-disc`](README.md#gcc-build) builds a playable Dreamcast disc with GCC 16.2 and [SH4ZAM](#sh4zam-and-the-runtime). Use `make dc` for the game files alone.

## Gameplay fixes

The [matching build](TOOLCHAIN.md) reproduces each release’s binaries byte for byte. In the GCC build we fix crashes, lost progress and broken scenes across every affected release. Each disc keeps its story, language options and video modes.

### Fixed across all three releases

- [Ice Cap](modules/stg08/icecap.c) clears Sonic’s backward drift so he can reach the snowboard after the camera pan
- [Taking the train to Mystic Ruins](src/system/task.c) no longer stretches Sonic’s model across the field
- [Tails’ scene after Emerald Coast](src/event/play.c) keeps its music when Station Square queues a track
- [Skipping the scene after Egg Hornet](events/shared/mover.c) no longer crashes when Eggman’s claw disappears

### Saving an upgrade

US 1.005 and Europe 1.003 [save when you pick up an upgrade](src/object/level_item.c). The save records the new item, but the last story checkpoint can be in another room. These releases also change where you resume.

| Pickup | Where you resume |
|---|---|
| [Light Speed Shoes](modules/adv00/script_sonic_sewer.c) | Back at the shoes until Sonic leaves the sewer |
| [Jet Booster](modules/adv01obj/script_e102_amy.c) | Back at the booster until Gamma unlocks the Egg Carrier lift |
| [Shovel Claws](modules/adv02/script_knuckles_mountain_chaos4.c) | Inside the [monkey door](modules/adv02/mountain_door.c) until Knuckles breaks the first cage |

**Japan 1.007 still lacks both changes.** The pickup save and [restart positions](TESTING.md#comparing-releases) belong together. Saving the pickup without changing where Knuckles resumes could strand him on the wrong side of the closed door.

### Other story differences

In Japan 1.007, [dialogue](src/event/script.c) can change a story flag the script never mentions. The Japanese GCC build already fixes this. US and Europe got it right on disc.

Two smaller changes in US and Europe are candidates for Japan.

- [Amy’s story](modules/adv03/script_amy_tikal.c) advances if she’s already in the next part of the Past
- [Tails’ win over Egg Walker](src/progress/progress.c) sets the flag a [Station Square hint](modules/adv00/people.c) checks

## Build model

GCC moves functions and data around. When a pointer’s target moves, the address stored on disc goes stale. Even `0.1F` [rounds differently](#floats) under Hitachi’s compiler.

[`dc.mk`](dc.mk) handles the build in four steps.

1. **Compile.** GCC compiles the C sources. [`inline.py`](tools/inline.py) extracts SHC inline assembly. [shckit](https://github.com/reshaped/shckit) translates it and the `.src` files for GNU as.
2. **Check the data.** [`content.py`](tools/content.py) writes `build/gen/IMAGE/content.c`. The build links the [data](#content) at its original addresses, compares it with the disc and checks [references between images](#imports-and-the-census).
3. **Link.** [`ld.py`](tools/ld.py) [links in two passes](#coordinated-link) to resolve those references. [`verify.py`](tools/verify.py) checks the addresses and declarations.
4. **Write the files.** [`publish.py`](tools/publish.py) checks the [RAM limits](#memory-contract-and-disc) and writes each file under `build/dc/` at its path on disc. [`disc.py`](tools/disc.py) uses the [manifest](tools/manifest.py) to build and check the new [disc](#disc-layout).

The link removes the previous manifest and disc when it starts. A failure before that point can leave old files behind.

## Toolchain

On first use, Make downloads binutils 2.47, GCC 16.2.0, GMP, MPFR and MPC. It checks the archives against [`tools/SHA256SUMS`](tools/SHA256SUMS) and builds a little-endian, single-precision SH-4 compiler and libgcc under `tools/sh-elf/`. Build logs stay in `build/toolchain/` on failure.

The compiler needs link-time optimization (LTO) and linker plugins. Before installing it, Make checks for `lto1`, `lto-wrapper`, `collect2` and `liblto_plugin.so`.

`tools/sh-elf/request.txt` records the inputs, hashes, host (`uname -sm`) and configure flags. The receipt uses `CURDIR` in place of the checkout path. If it’s missing or disagrees with the requested build, move `tools/sh-elf/` aside and run the command again.

To use an existing installation, set `SH_ELF` to its root directory.

```sh
make dc SH_ELF=/opt/sh-elf
```

The build looks for `sh-elf-gcc`, `sh-elf-as`, `sh-elf-ld` and `sh-elf-ar` in `bin/`. It needs one copy each of `cc1`, the LTO tools above, `libgcc.a` and the GCC headers. The [tests](TESTING.md#gcc-build) also use `sh-elf-objcopy` and `sh-elf-objdump`. The [float pass](#floats) targets GCC 16.2.0.

Objects, generated sources, checks and links record their commands in `.cmd` files. A change to compiler flags rebuilds the affected objects. A comment in a makefile leaves the commands unchanged. Stub includes and checks of the original file hashes have no command records. Remove their outputs to rerun them after a recipe change.

## Switches

Two switches select code in shared sources.

| Build | `DREAMCAST` | `NONMATCHING` |
|---|---|---|
| Matching (SHC) | Yes | No |
| Dreamcast (GCC) | Yes | Yes |
| [PC port](ENGINE.md#native-game) (Clang) | No | Yes |
| [clang-tidy](compile_flags.txt) | No | No |

Use `#ifdef DREAMCAST` for SH-4 instructions and console extensions. Use `#ifdef NONMATCHING` for code shared by GCC and the PC port. The matching implementation goes under `#else`. Leave the first branch empty if only SHC needs the code, as in [`stdarg.h`](sdk/include/stdarg.h).

[`guards.py`](tools/guards.py) checks these forms during `make lint`. It rejects `#ifndef`, `#if` and `#elif` for these switches, local `#define` or `#undef` directives, and tests of `MATCHING`, `PORT`, `GCC` or `__clang__`. [Region guards](TOOLCHAIN.md#regions) select the disc version independently.

Keep the guard around the smallest complete declaration, statement or initializer row that differs. When both branches share a body, guard just the [condition](modules/stg07/boulder.c) or [function signature](sdk/ninja/njTexList.c). A directive inside an expression breaks the source checks.

### Storage

SHC can place two arrays side by side. GCC can move them apart. Where the game reads across that boundary, the GCC build gives both arrays [one owner](src/object/piece.c). It also allocates storage for symbols that the matching link binds at a fixed address, such as [`texture_buffer`](src/main.c).

## Where the code lives

[`NONMATCHING_C`](config/jp/compilers.mk) lists five game sources that SHC skips. The matching build and `make progress` exclude them. Formatting, tag checks, import checks and the census cover them.

| File | Responsibility |
|---|---|
| [`pace.c`](src/system/pace.c) | Choose the view and request a frame rate at the end of each frame |
| [`port.c`](src/system/port.c) | Read controller shortcuts, change display settings and advance the fade during a skip |
| [`present.c`](src/system/present.c) | Record and replay draws for the [second picture](ENGINE.md#60-fps) |
| [`skip.c`](src/event/skip.c) | Run a skipped event through its remaining steps |
| [`model.c`](src/draw/model.c) | Draw models through the [Dreamcast renderer](engine/dc/sa1/model.c) in place of `model.src` |

[`port.h`](src/system/port.h) declares the game’s interface to these routines. [`chord.h`](src/system/chord.h) shares the controller shortcuts and readout state with the Dreamcast and PC overlays.

[`config/dreamcast.mk`](config/dreamcast.mk) also replaces selected Ninja and SDK objects and adds [engine sources](engine/dc). The link omits the matching build’s [graft donor](TOOLCHAIN.md#grafted-r10). SH4ZAM’s SH-4 backend goes into `build/dc/sh4zam/libsh4zam.a` and [`divide.s`](engine/dc/divide.s) into `build/dc/engine/dc/libdivide.a`.

## Flags and warnings

[`config/gcc.mk`](config/gcc.mk) sets `GCCFLAGS` per source. Most game code builds at `-Os`. Sources that take a large share of frame time in the profiles go in `GCC_HOT` and build at `-O2`. The model walk uses `-O3` with loop unswitching and path splitting disabled to limit instruction cache pressure.

GCC uses `-O0` for sources marked `-optimize=0` in SHC’s configuration unless `GCC_IGNORE_SHC_O0` lists them. The PC float pass also reads `-fpu=single`, `-double=float` and `-aggressive=2`. Check both builds before changing those flags in a region’s [`compilers.mk`](config/jp/compilers.mk).

GCC and GNU as treat warnings as errors. GCC ignores SHC’s `#pragma inline` and `#pragma section`. [`test_make_dc.py`](tests/test_make_dc.py) checks for other unknown pragmas in game C.

## SHC’s C under GCC

SHC compiles the shared game code as C89. GCC uses GNU C17, so Dreamcast additions such as [`sprite.c`](engine/dc/sa1/sprite.c) can declare variables in loop headers. If a change to shared C moves the matching bytes, put the alternative behind a [guard](#switches). Keep static objects that only the linker needs with `__attribute__((used))`, as in [`head.h`](events/shared/head.h).

### GNU assembly

GCC uses the operands and clobbers of an extended `asm` statement to schedule code around it. [`asms.py`](tools/asms.py) checks the following during `make lint`.

- Use `volatile` on statements with outputs if they also affect state GCC can’t see. Examples include `XMTRX`, FPU modes, system registers, store queues, `TAS.B` and calls. A cache prefetch, `MOVCA.L` or balanced `FSCHG` pair alone needs no `volatile`. A store-queue send does. Both prefetches and sends use `PREF`, so the checker can miss a send when another statement filled the queue.
- Name each register as an operand or clobber. A clobber must be written before any read. Set each write-only output on every path where C uses its value. Lint checks for a write on at least one path. Include implicit effects such as `MACH` and `MACL` for multiplies, `PR` and `T` for calls, and `T` for comparisons.
- Name the memory operands when possible. Use `"memory"` when the operands cannot bound the access, as with calls, locks and store queues. An empty `asm` statement with `"memory"` acts as a compiler memory barrier.
- Write the template, qualifiers, constraints, operands and clobbers directly. Macros that supply parts of the statement fail lint.

[`config/asms.txt`](config/asms.txt) records exceptions by function and finding. For example, `set_imask` uses `"memory"` to keep memory operations on the correct side of a mask change. Unused exceptions fail lint. The checker also reports statements that clobber more than eight floating-point registers or need more than four moves per non-move instruction around `FIPR`.

## Floats

| Expression | SHC | GCC |
|---|---|---|
| `0.1F` | `0x3dcccccc` | `0x3dcccccd` |
| `1.0F / 6.0F` in `e102_actions` | `0x3e2aaaaa` | `0x3e2aaaab` |

In both examples, SHC truncates toward zero and GCC rounds to nearest. [`GCC_AS_SHC`](config/gcc.mk) enables `-ffast-math -ffp-contract=fast -mno-ieee`, so GCC can also regroup expressions and combine a multiply and an add into one `FMAC`.

### Comparisons and exact zero

With these flags, GCC can use `FCMP/GT` for negated comparisons without a call to `__unordsf2`. Fast math assumes finite values and treats both signs of zero alike. Code that depends on NaN, infinity or negative zero reads the bits with [`float_bits.h`](sdk/include/float_bits.h). See [`pose_cut`](src/system/present.c) and [`path_axis_position`](src/path/curve.c).

In a cross product, fusing one multiply with the subtraction can leave a small residual even when the two products are equal. That changes a parallelism test against zero. [`polygon_normal_unfused`](engine/dc/unfused.c) compiles outside LTO with `-fno-fast-math -ffp-contract=off`. Ninja’s [line](sdk/ninja/njIsParalellL2PL.c) and [plane](sdk/ninja/njIsParalellPL2PL.c) tests use `shz_opaquef` to round the products separately. The general [`njOuterProduct`](sdk/include/ninja_zam.h) still uses SH4ZAM’s fused cross product.

### Disc data and PC arithmetic

For the GCC build, [`floats.py`](tools/floats.py) rewrites only generated [content](#content). The PC build also runs the pass on game C. It writes SHC’s values as hexadecimal constants (`0x1.999998p-4F` for `0.1F`) and reconstructs static initializers using each source’s compiler release and flags.

- SHC folds runs of constants in multiplication and addition chains. Some sources spell out the grouping, as in [`race_rival_init`](modules/al_race/race_rival.c) and [`path_curve_sample`](src/path/curve.c).
- With `-aggressive=2`, the pass rejects division of a variable by a constant whose reciprocal has no exact representation as a normal float.
- [`float_fuse.py`](tools/float_fuse.py) models the `FMAC` rules of R26 and R32. The native build uses `-ffp-contract=on` for those releases and `off` for the others. R10 never fuses.
- For assembly, `floats.py --assembly` rejects `.FDATA.S` literals near a rounding tie where asmsh and GNU as can disagree.

## Inline assembly

[`inline.py`](tools/inline.py) extracts the active inline bodies and `#pragma asm` blocks from C. [shckit](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/translate.md) translates them to GNU as syntax. The generated C includes the result in a file-scope `asm` statement.

GCC can call a body that SHC expanded inline. A body that expects a value in a caller’s register can therefore break. [`tags.py --abi`](tools/tags.py) checks the [assembly tags](TAGS.md#assembly) on these bodies and on standalone `.src` files. Each exception in [`CONTRACTS`](config/gcc.mk) explains how the GCC caller supplies the expected state or why the function has no such caller.

## SH4ZAM and the runtime

Make fetches the [SH4ZAM revision](https://github.com/gyrovorbis/sh4zam/tree/1707a39701429066c6eb5787d2dbe6670be27cb6) pinned in [`dc.mk`](dc.mk) and checks each file against `tools/SHA256SUMS`. `GCC_SH4ZAM_FLAGS` selects the same fast math options as the game. SH4ZAM keeps its own struct packing and compiles without the float pass.

### Vector and matrix operations

[`ninja_zam.h`](sdk/include/ninja_zam.h) maps Ninja calls to SH4ZAM. [`turn.c`](engine/dc/turn.c) and [`xmtrx.c`](engine/dc/xmtrx.c) combine sequences of matrix operations that would otherwise push and pop the matrix stack. For each replacement in `src/` and `modules/`, [`windows.py`](tools/windows.py) checks the call under `NONMATCHING` against the original sequence under `#else`.

The game calls the SH-4 implementations of `FSRRA`, `FSCA` and `FSQRT` directly. This avoids differences in constant folding and inlining that cost 692 bytes across seven images. Both game code and SH4ZAM define `SHZ_SH4_DOT_FIPR` so dot products and squared lengths use `FIPR`. [`config/gcc.mk`](config/gcc.mk) records the size and placement costs of compiling without it.

A null matrix pointer selects the SH-4’s current matrix, `XMTRX`. Operations on a matrix in memory leave the current matrix intact. For example, [`njMultiMatrix`](engine/dc/ninja/njMultiMatrix.c) saves it to an aligned local while multiplying in memory.

`FRCHG` swaps the two floating-point register banks. GCC doesn’t track the bank selection in `FPSCR.FR`.

- For [`njRotateXYZ`](engine/dc/ninja/njRotateXYZ.c) and [`njRotateZXY`](engine/dc/ninja/njRotateZXY.c) on `XMTRX`, zero angles do nothing. A single nonzero angle selects a rotation that restores the caller’s bank. A fused turn about two or three axes leaves the banks swapped.
- `njMultiMatrix` swaps banks whether the destination is `XMTRX` or a matrix in memory. [`njRotate`](engine/dc/ninja/njRotate.c) does the same for a nonzero axis.
- [Kamui callbacks](sdk/include/kamui.h) must return with the caller’s bank selected. [`longjmp`](sdk/include/setjmp.h) expects the bank that `setjmp` used. [`rfExecFiberServer`](sdk/shinobi/rfiber.c) restores the scheduler’s bank on resume.

| Alignment | Uses |
|---|---|
| 4 bytes | Caller matrices passed through the unaligned load and store routines |
| 8 bytes | Paired loads and stores of `shz_mat4x4_t` and the input matrix for [`njCalcVector`](engine/dc/ninja/njCalcVector.c) |
| 32 bytes | `shz_xmtrx_store_aligned32_4x4` and the [matrix stack](src/main.c). `njPushMatrix` claims both cache lines of each 64-byte slot with `MOVCA.L`. |

`-fpack-struct=4` reproduces SHC’s struct packing. [`njtypes.h`](sdk/include/njtypes.h) uses `pack(8)` for `NJS_VIEW` and `NJS_LIGHT`.

### Numerical limits

**Matrix inversion.** [`njInvertMatrix`](engine/dc/ninja/njInvertMatrix.c) uses SH4ZAM’s block-triangular inverse on a copy. It assumes `m[3]`, `m[7]` and `m[11]` are zero. It squares the 3 × 3 determinant and `m[15]` to compute their reciprocals with `FSRRA`. If either magnitude falls below `2^-63`, the function fills the matrix with `3.4e38` and returns `FALSE`. At `2^64` and above, the square overflows and the inverse can be wrong even when the function returns `TRUE`.

**Division.** `shz_divf_fsrra` divides by the magnitude of the divisor. Both it and `shz_divf` square the divisor, so its magnitude must be at least `2^-63` and less than `2^64`. Below that range the square flushes to zero. Above it the square saturates under round-to-zero. Vector lengths in Ninja’s distance routines must be at least `2^-31.5` and less than `2^32`.

[`njDistanceL2PL`](sdk/ninja/njDistanceL2PL.c) uses `FDIV` for nearly parallel slopes. [`batch.h`](engine/dc/batch.h) also keeps `FDIV` for the tile accelerator’s `1/z` so coplanar draws have identical depth.

**Angles.** [`atan2f`](sdk/runtime/atan2f.c) uses SH4ZAM’s seven-term arctangent. [`atan2`](sdk/runtime/atan2.c) calls it directly. The error bounds are `1e-6` radians for arctangent and `8e-6` for `asinf` and `acosf`. [`angle_arc_tan2`](engine/dc/math.c) rounds the result to a Ninja angle unit.

SH4ZAM squares the sum of the input magnitudes. `atan2f` rescales both inputs by a power of two when the sum falls below `2^-58` or reaches `2^58`. `atan2f(-0.0F, -1.0F)` returns −π. At the origin it returns zero with the sign of `y`. One infinite input gives an axis angle and two give a diagonal. The inverse sine and cosine clamp out-of-range inputs to the endpoints.

### Memory copies

The width of a store matters outside system RAM. For example, `njSetPaletteData` writes palette registers, so `njMemCopy4` uses `shz_memcpy4` for 32-bit stores. The filesystem, VMU, flash, Maple, ADX and movie code also select copy routines by access width.

`memcpy` and `memset` use SH4ZAM only in [system RAM](sdk/include/zam.h). `memcpy` also checks for overlap. For a non-overlapping copy of at least 256 bytes with a four-byte-aligned source, `shz_memcpy` copies four cache lines at a time with `MOVCA.L`. Saving floating-point registers and `XMTRX` takes up to 95 bytes of stack. Shorter copies use four, two or one byte per access according to alignment.

### Integer division

GCC calls `__sdivsi3_i4i` and `__udivsi3_i4i` for 32-bit integer division. A zero divisor makes libgcc issue a misaligned table load. The linker [wraps both calls](tools/gcclink.py) with [`divide.s`](engine/dc/divide.s), which returns zero for division by zero and costs five instructions for a nonzero divisor. The wrappers clobber only `R0`, `R1` and `T`.

GCC computes the remainder as `x - x / y * y`. When the wrapper returns zero for the quotient, the subtraction leaves `x`. Division by zero is undefined in C. Code that needs SHC’s zero result must [check the divisor in C](modules/b_e101_r/e101_mk2.c).

## AICAflow

The default build uses Sega’s sound driver. To use [AICAflow](https://github.com/dfchil/AICAflow), point `AICAFLOW` at a checkout with firmware ABI 16, support for the G2 lock and a 64 ms stream clock interval. [CI](.github/workflows/check.yml) pins a compatible revision.

```sh
make dc-disc AICAFLOW=/path/to/AICAflow
```

Add `AICAFLOW_REPORT=1` to print sound counters on the kos-tool console or `AICAFLOW_SFX_ONLY=1` to silence music and voices.

[`qsound.py`](tools/qsound.py) extracts and verifies the coefficients for 32 QSound positions from the original driver. The build appends them to AICAflow’s firmware and writes `SONICADV/MASARU.DRV` on Japanese and US discs or `SONICAD/MASARU.DRV` on European discs.

| Component | Implementation |
|---|---|
| Startup, banks and sound ports | [`aicaflow_shinobi.c`](engine/dc/aicaflow/aicaflow_shinobi.c) and [`aicaflow_sound.c`](engine/dc/aicaflow/aicaflow_sound.c) replace Shinobi’s sound library |
| Music, speech and movie sound | [`mw_afx.c`](engine/dc/aicaflow/mw_afx.c) connects Sofdec to AICAflow streams |
| Effects | [`sfx.c`](engine/dc/aicaflow/sfx.c) plays bank programs and sequences. [`fx.c`](engine/dc/aicaflow/fx.c) installs the DSP program, adjusts reverb and moves the four QSound channels. |
| Startup logos | The [AICAflow splash](engine/dc/aicaflow/splash.c), SH4ZAM splash and math helpers for `exp` and `pow` fit in `ADVERTISE`, outside the main executable |

In the US and European releases, Sofdec pauses a stream by rotating its rings to the playback position and sets volume in tenths of a decibel. Those releases also give movies a smaller vertex buffer. [`movie.c`](modules/movie/movie.c) runs a sound frame before restoring the game display so closed streams release their buffers in time for the larger allocation.

On a Dreamcast, all three releases have played the logos, both opening movies, the title screen and the demos with sound. Skipping a movie with Start, later movies and the credits still need a listening test.

### ADX decoding

With `AICAFLOW` set, [`ADXPD_ExecHndl`](sdk/sofdec/adx_xpnd.c) calls [`adx_decode_ste_aicaflow`](sdk/sofdec/adx_dcda.c). The SH-4 stereo decoder needs a two-byte-aligned input, two 32-byte-aligned outputs and no end marker in the paired blocks. Otherwise the C decoder takes over. [Mono decoding](sdk/sofdec/adx_dcd2.c) stays in C.

Keeping the choice outside `ADX_DecodeSteFloat` lets that function fit its slot in [`kernel.txt`](config/jp/1st_read/kernel.txt). [`dc.mk`](dc.mk) defines `AICAFLOW_ADX` for the two sources and assembles `driver/sh4/src/adx_sh4.s` into `libdivide.a`. [`test_adx_decode.py`](tests/test_adx_decode.py) checks the C function’s size and compares both decoders’ samples and history.

## Content

Move a function by two bytes and every pointer to it on the disc is now two bytes off.

[`content.py`](tools/content.py) reads the [generated ranges](TOOLCHAIN.md#generated-ranges) in each image’s `data.txt`. It turns pointers into references to symbols or to strings declared in the source. A type or a `vouched` row must identify each pointer. Outside a string, a word whose value falls in the RAM range needs an explanation. Other values, including null, stay numeric.

In `1ST_READ.BIN`’s generated data, only `path_lists` points into other images. Each row has a stage and act key. The stage tells [`content.py`](tools/content.py) which loaded images can supply the paths.

GNU ld first links the data at its original addresses so `cmp` can check it against the disc. The final link updates the pointers and keeps the definitions in order. The game sometimes reads straight off the end of one array into the next. Keep those groups together in [`data.txt`](config/jp/stg04/data.txt) and in [source definitions](modules/minicart/object_textures.c).

## Imports and the census

An **import** is a name one image takes from another. Two stages can load different code at the same address. To find the right definition, [`imports.py`](tools/imports.py) follows the loader tables.

- `make dc-check` and `make dc` check both sides of each guard in `1ST_READ.BIN`. Every reference needs a stage that loads the provider or an entry in [`uses.txt`](config/jp/1st_read/uses.txt). Missing imports, unused entries and addresses outside `splits.txt` fail the build.
- `make check` checks the other end. The provider’s SHC, asmsh or stub object must define the name at the recorded address. This check skips generated ranges and unplaced addresses.

[`census.py`](tools/census.py) looks for numbers that could be addresses. Each has one of three meanings.

| Kind | Meaning |
|---|---|
| `anchor` | Fixed address |
| `placed` | Address that moves with the link |
| `data` | Ordinary number |

In `1ST_READ.BIN` the census flags unclassified addresses in RAM past the image. In `NONMATCHING` code it flags numbers that match any address named in the tables. With `--disc` it also checks motion files for pointers into `1ST_READ.BIN` that would stay behind when the target moves.

[`make dc-check`](TESTING.md#gcc-build) covers the main executable’s sources and tables. `make dc` adds generated data, motion files and the rest of the `NONMATCHING` code. The host compiler’s include logs are in `build/reads/`.

## Coordinated link

Each image starts at the base in its table. The [whole link](TOOLCHAIN.md#build-model) gives the default object order. Records at fixed offsets, such as an event’s header, come first. `DEND` ends `ADVERTISE`. The fish models end `STG08`.

### Operand cache

The SH-4 has 16 KB of operand cache. Address bits 5–13 select a cache set. For images with code, [`DC_STARTS`](config/dreamcast.mk) aligns nonempty `.rodata`, `.data` and `.bss` sections to 16 KB by default. A bigger function can move a section without changing its starting set.

- When `.data` has its own boundary, content comes first so later objects can’t shift the models. In `.rodata`, strings come last so they can’t shift the tables. Objects can still move within a section.
- Where `data` rows open a section, the rest of the section gets its own 16 KB boundary.
- [`task.c`](src/system/task.c) aligns the heap to 16 KB. [`model.c`](src/draw/model.c) starts the draw scratch past `_nj_parameterkm_` (or on set 0 when the line past that header lies in sets 128–511), keeping the scratch up to set 255 clear of palettes 0–3 and `draw_unlit_offsets` in sets 256–511 of `.bss.sa1_live_colors`.

An image’s `kernel.txt` can select sections with `starts` or turn off alignment with `packed`. Japan’s [`1ST_READ.BIN`](config/jp/1st_read/kernel.txt) fits by placing `.data` directly after `.rodata`. [`EV0034`](config/jp/ev0034/kernel.txt) uses `packed`. If an image outgrows its load area, the build reports the byte budget.

### Instruction cache

The SH-4 has 8 KB for instructions. `kernel.txt` places hot code in that cache. In every region, [`MOVIE.BIN`](config/jp/movie/kernel.txt) keeps the code every picture runs clear of the I/P and B macroblock loops, which can share sets. In the Japanese build, five draw kernels at the front of [`1ST_READ.BIN`](config/jp/1st_read/kernel.txt) occupy disjoint cache sets, other windows hold object walks, collision sweeps, land culling, near clipping and sprites, and [Emerald Coast](config/jp/stg01/kernel.txt) fits the pier pieces and the orca rock around the main executable’s draw code.

In a table with `window` rows, each kernel gets a run of cache lines with room to grow. Otherwise it has only the lines its code fills. The link checks the window bounds and looks for collisions within a kernel and between kernels that can run together. An `over` row allows a specific overlap.

After the kernels, `warm` rows place frequently called functions. [`order.py`](tools/order.py) chooses positions from [profiles](config/jp/1st_read/heat.txt) of Emerald Coast, Windy Valley and Sky Deck. A `window warm` row reserves room for changes. The link checks the bounds in [`order.txt`](config/jp/1st_read/order.txt) without repeating the search.

| Command for Japan | Placement |
|---|---|
| `make dc-order` | Move only the rows that outgrew their slots |
| `make dc-order SEARCH=1` | Search again for all rows |
| `make dc-order PACK=1` | Pack the rows end to end |

### Literal pools

In Japan’s `1ST_READ.BIN`, `data` rows put the Ninja globals used for drawing at the front of `.bss`. The primary draw kernels’ literal pools occupy operand-cache sets 5–254.

For each kernel literal pointing into a `data` row or into data placed last, the linker tracks the cache lines covering up to 64 bytes starting at the target, stopping at the end of the object. For objects larger than 256 bytes it tracks only the target line. It shifts each movable row by the fewest lines that avoid the literal pools, honors `over` exceptions and checks again after alignment. It can only see direct references.

### Last and cold placement

[`LINKED_LAST` and `LINKED_LAST_DATA`](src/system/port.h) place functions and data after regular code and data. The `last` rows order the functions. The data keeps its normal link order.

A `cold` row moves an entire source past those placements, including its strings and BSS. [`overlay.c`](engine/dc/overlay.c) and [`owner.c`](engine/dc/owner.c) go there in that order so an edit to the readout leaves the draw code in place.

### Two passes

[`ld.py`](tools/ld.py) coordinates the images in two passes. The first pass establishes the layout and exported addresses. The second resolves references and must reproduce the layout exactly, including `STARTOF` and `SIZEOF`.

For an undefined name, the linker tries an image-specific import before a rule for `EVERY`. The rules come from the region’s [main executable imports](config/jp/1st_read/imports.txt), [`config/imports.txt`](config/imports.txt) and any [AICAflow](#aicaflow) additions. Next it tries a memory anchor, then a definition inside another live image. The loader’s [hand-offs](TOOLCHAIN.md#image-tables) are an exception. Unresolved names stop the link and appear in `build/dc/link/unbound.txt`.

[`verify.py`](tools/verify.py) checks the bindings, anchors, archive members and DWARF types and alignments against the definitions. [`declarations.txt`](config/declarations.txt) lists exceptions.

## Memory contract and disc

[`memory.py`](tools/memory.py) checks which images can live in RAM together. It reserves the loader’s work area, the `ADVERTISE` backup and the Zero and E-101 mkII banks. Every image has to fit in RAM, and every compressed stream has to fit in its work area.

[`event_load`](src/event/play.c) clears a fixed range before it reads an event. On the original discs, 17 events can leave part of their BSS beyond that range. In the GCC build, any event that extends past it carries its own zero-filled BSS. The build also zeros `MOVIE.BIN`’s `BSG`.

[`publish.py`](tools/publish.py) checks the ranges `_INITSCT` clears in `1ST_READ.BIN` and, in Japan, `LOADER.BIN`. It also checks the `PSGSFD` sections in `MOVIE.BIN` against `MPV_Init`.

The [collision index](src/collision/polygon.c) borrows up to 32 KB from `syMalloc`’s largest free block after a land loads. It gives that space back before the next land read. Kamui’s vertex buffer and the land file use the same heap at other times. Kamui’s wait callback builds the index. Only the movie player replaces that callback, between stages.

### Disc layout

[`disc.py`](tools/disc.py) checks every replacement against the manifest. The main executable keeps its last sector and cannot grow past its original sector count. If it needs fewer sectors, it starts later.

Other files keep their first sector unless they need more sectors. The builder moves files in path order to the first free range that fits. If that fails, it restores the map and tries the largest files first. On the European disc there’s only one hole big enough for `MOVIE.BIN`.

The builder checks the RAM limits and disc map, then reads back every file it replaced before publishing `build/dc/disc/`.
