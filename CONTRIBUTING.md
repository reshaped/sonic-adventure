# Contributing

Contributions are welcome! There's plenty of logic in this repo that we need to understand better.

A better name, a comment that explains the game's behavior or unusual code, or a clearer C spelling for a function that already matches is worth sharing. So is a typed declaration for data that a `gen/` range imports from the disc, matching C in place of open assembly (`make review` lists each `@asm open` tag), stronger evidence for a [tag](TAGS.md), or an improvement to the build and its tools.

Not sure about something? Open an issue, or a draft pull request with whatever you've got. It doesn't have to be finished. [README.md](README.md#build) gets you to a first build.

## Sending a change

Send pull requests against `main`, one change per commit, with a subject that says what changes. In the pull request, say what changed, which binaries it affects, which [checks](#checks) you ran, and what's still uncertain. A sentence or two is plenty for a small fix.

By sending a pull request, you dedicate whatever rights you hold in your change to the public domain under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Never commit the disc's files, or anything that make extracts from them.

No disc? You can still read the code, run the disc-free checks, and open a draft that says what's unverified. Changes to matching sources, tables or tools get the full build with the disc before merging: `make check` can't stand in for it. Changes confined to non-matching code don't need a matching rebuild. Run the checks for each affected port: `make dc` and `make dc-disc` for Dreamcast, `make pc` and `make native` for PC. Run `make engine-test` for engine changes.

Call out changes to recorded hashes, code accounting, splice rules or other verification tables separately ([What passing means](#what-passing-means)).

## Checks

| Command | Result |
|---|---|
| `make` | Every binary in the selected region rebuilds byte for byte against the disc, PRS compression and all. |
| `make relink` | Each binary's objects link in one pass, and the result matches its splice byte for byte (`REGION=jp` only; [Build model](TOOLCHAIN.md#build-model)). |
| `make shift` | Each whole link is tested at two shifted bases. Every aligned 32-bit word moves by both shifts or stays unchanged under both; `config/jp/kept.txt` accounts for unchanged values in the binary's span (`REGION=jp` only; [Build model](TOOLCHAIN.md#build-model)). |
| `make check` | Without the disc, checks linked-source hashes, imported definitions, tracked offset tables and README.md's numbers. It also checks that every byte of code has a writer. |
| `make test` | The tests for the tools, builds and ports pass, and the vendored tools match their pins. |
| `make lint` | C and engine C++ formatting, C diagnostics, `.src` checks, tags ([What lint checks](TAGS.md#what-lint-checks)), guards ([Switches](PORTS.md#switches)), tests of `REGION` ([Regions](TOOLCHAIN.md#regions)), the port's `asm` statements ([SHC's C under GCC](PORTS.md#shcs-c-under-gcc)) and turn-kernel windows ([SH4ZAM and the runtime](PORTS.md#sh4zam-and-the-runtime)). |
| `make review` | Tag checks and a list of the `@asm open` tags ([Assembly evidence](TAGS.md#assembly-evidence)). |
| `make dc` | Compiles the GCC Dreamcast port with warnings as errors, checks the disc-derived content, imports and memory limits, and links every image anew ([Build model](PORTS.md#build-model)). |
| `make dc-disc` | Builds a disc from the port's link, checks replaced files against the manifest and preserves the other files' placements ([Memory contract and disc](PORTS.md#memory-contract-and-disc)). |
| `make dc-stubs` | Runs `dc-check` and compiles the sources that read disc data with placeholder initializers. Run it alone. Its extra objects stay out of the sums. The next disc build recompiles them with the actual data. |
| `make dc-check` | Without the disc, builds the port's disc-independent objects and supporting tools. It writes hashes to `build/dc/check.txt` for those objects, `libsh4zam.a`, `libdivide.a`, the toolchain's `libgcc.a` and prskit's compressed output for two files. It also checks import uses, the disc-free part of the census and that each source with initializers from the disc has a readable offset table. Compare the sums across hosts at the same commit, checkout path and `SH_ELF` ([Build model](PORTS.md#build-model)). |
| `make pc` | Builds the PC game, `play`, from the disc; it doesn't run it ([Native game](ENGINE.md#native-game)). |
| `make native` | Runs `play` headless for 600 vsyncs with Emerald Coast's first act as the target, and checks that missing startup symbols are rejected ([Starting the game](ENGINE.md#starting-the-game)). |
| `make engine-test` | Compiles and runs C17 and C++17 code against the engine's C ABI, and runs the engine tests ([Build goals](ENGINE.md#build-goals)). |
| `make accept` | On a tree matching `HEAD`, runs `lint`, `all`, `check`, `dc-disc` and `test` for the selected region with stock audio. It clears AICAflow environment settings and rejects explicit variant requests. Use `make dc-disc` to build those separately. Japan adds `dc-check`, `dc`, `pc`, `native` and `engine-test`. It records the commit, region, gate results, manifest and output hashes, and verified counts in `build/accept.txt`. Does not run `relink` or `shift`. |

**Host and disc requirements:**

- **No disc or SHC:** `make test` (needs `git` and a C compiler), `make review`, `make lint` (downloads pinned clang-format/clang-tidy wheels on first use), and `make dc-check` (needs the GCC toolchain). `make test` skips toolchain-dependent tests unless `SH_ELF` is set, in which case a missing tool fails.
- **SHC + wibo, no disc:** `make check` and `make offsets` (x86-64 Linux). If `make check` reports stale `README.md` numbers, run `make progress`.
- **Disc + SHC:** `make`, `make relink` and `make shift`.
- **Disc, no SHC:** `make dc` and `make dc-disc` (build GCC and fetch SH4ZAM on first use; `make dc-disc` requires the `.gdi` and tracks, not just extracted files).
- **PC and engine goals (Python 3.9+):** `make pc` needs the disc, a C compiler, `clang`, `readelf`, `nm`, `objcopy` and a C++17 toolchain (downloads Vulkan headers, glslang and `pl_mpeg` on first use); `make native` also needs `strip` (no display); `make play` needs SDL3 and Vulkan; `make engine-test` needs Clang and C++17 without the disc (some tests also use SDL3, SH4ZAM or `SH_ELF`). On a Mac, Homebrew's LLVM, `aarch64-elf-binutils` and glslang take the place of `clang`, the binutils and the fetched glslang ([On a Mac](ENGINE.md#on-a-mac)).
- **Acceptance:** `make accept` needs the tools and disc for the gates it runs in the selected region ([Build](README.md#build)).

What passing doesn't show:

- **`make relink` doesn't check every reference between sources.** If the tables give an address inside the binary for a name that the objects refer to but don't define, the whole link binds the name at that address, as each source's own link does. `make relink V=1 -W tools/relink.py` lists each one ([Build model](TOOLCHAIN.md#build-model)).
- **`make shift` doesn't rule out fixed addresses in a binary.** A word that keeps a value inside the binary passes where `config/jp/kept.txt` gives a reason, and a reason is a reviewer's reading of the bytes, not a proof. `make shift` leaves other binaries at their original addresses, so it can't tell a hard-coded address into one from a linked reference ([Build model](TOOLCHAIN.md#build-model)).
- **`make check` is not a full rebuild.** It doesn't build any binaries or `gen/` ranges. For a source with initializers from the disc, it checks the [stub build](TOOLCHAIN.md#build-model), which uses placeholders for the data. Only the goals that need the disc check its data.
- **Lint and review check a tag's form, not its argument** ([Reviewing a tag](TAGS.md#reviewing-a-tag)).
- **Clang's diagnostics help us read the C; they don't establish a match.** Clang reads the stub's placeholders and never sees inline assembly's instructions. SHC's output and the byte comparisons decide whether the reconstruction matches ([C for SHC](TOOLCHAIN.md#c-for-shc)).
- **The import and census checks don't prove every name or address is right.** Different images can define a name at the same address. The import check reads the stage loads from `loader_read_stage_files` and uses `uses.txt`, which still needs review; the census catches literal addresses and simple expressions, not every address constructed at runtime ([Imports and the census](PORTS.md#imports-and-the-census)).
- **`make dc-check` is not `make dc`.** It doesn't link any images or check disc-derived content. Its sums aren't reference hashes. A match across hosts means the covered files agree: the objects, the archives (including the toolchain's `libgcc.a`) and prskit's compressed output for two files. The sums don't cover prskit or shckit themselves. Only the matching build verifies offset tables against stub builds.
- **The gates don't show how either port plays.** `make dc` and `make accept` don't boot the Dreamcast disc; `make native` runs without pictures, sound or a pad. Test the disc on a console, and the PC game with `make play`. `make accept` also doesn't run `make relink` or `make shift`.

CI runs `make test`, `make check` and `make lint`, and builds gdi and prskit. It has no disc, so it doesn't run `make dc`. `make check` and `make lint` run for JP, US and EU ([Regions](TOOLCHAIN.md#regions)). The GCC jobs run `make dc-stubs` for all three regions. The JP job also runs `make test` and `make engine-test` with the Dreamcast toolchain and SH4ZAM.

## One source, end to end

`modules/stg05/camera_sweep.c` holds a camera sweep, three functions that two stages use: Windy Valley (`STG02`) and Red Mountain (`STG05`). This example uses `REGION=jp`. The source compiles once, and each stage's table places the object at that stage's own addresses:

```sh
grep 'stg05/camera_sweep' config/jp/*/splits.txt
```

```text
config/jp/stg02/splits.txt:modules/stg05/camera_sweep.c           P        0x0c9032e0  0x0c9034c0
config/jp/stg02/splits.txt:modules/stg05/camera_sweep.c           D        0x0c9ec528  0x0c9ec534
config/jp/stg02/splits.txt:modules/stg05/camera_sweep.c           B        0x0ca15ba0  0x0ca15bc0
config/jp/stg05/splits.txt:modules/stg05/camera_sweep.c           P        0x0c902a00  0x0c902be0
config/jp/stg05/splits.txt:modules/stg05/camera_sweep.c           D        0x0caaf1a0  0x0caaf1ac
config/jp/stg05/splits.txt:modules/stg05/camera_sweep.c           B        0x0cadd690  0x0cadd6b0
```

`P` holds the three functions, `D` the 12 bytes of `sweep_unit`, and `B` the 32 bytes of the other variables. A source is a whole object, data and all ([Image tables](TOOLCHAIN.md#image-tables)).

Without the disc, build both linked sources and check their recorded hashes:

```sh
make -W modules/stg05/camera_sweep.c build/stg02/modules/stg05/camera_sweep.bin build/stg05/modules/stg05/camera_sweep.bin
grep 'modules/stg05/camera_sweep.bin$' config/jp/SHA256SUMS | sha256sum -c -
```

`-W` treats the source as modified, so make compiles it again. Both lines should end in `OK`.

With the extracted files under `orig/SONICADV/`, rebuild both stages and compare them with the originals:

```sh
make build/SONICADV/STG02.PRS build/SONICADV/STG05.PRS
cmp build/SONICADV/STG02.PRS orig/SONICADV/STG02.PRS
cmp build/SONICADV/STG05.PRS orig/SONICADV/STG05.PRS
```

`cmp` prints nothing when the files match. Had the source compiled to one different byte, the build would stop with:

```text
splice: modules/stg05/camera_sweep.c: its byte at 0x0c903460 differs from the disc's
```

Look at the source and its rows; don't change a hash just to make a mismatch go away ([What passing means](#what-passing-means)).

## Adding a source

The stored bytes for a new matching source already have a writer: another source, a `gen/` range or the linker's fill.

1. **Find every binary that holds the bytes.** If a source or `gen/` range writes the bytes, replace `WRITER` in `grep -l '^WRITER ' config/jp/*/splits.txt` with its path to list the binaries that place it. A `gen/` range belongs to one image, so a copy elsewhere won't show.
2. **Write the whole object**: every section, in declaration order ([C for SHC](TOOLCHAIN.md#c-for-shc), [Objects](TOOLCHAIN.md#objects)).
3. **Give it a compiler configuration** only if it needs one. Most sources use the compiler release and flags for their kind of code. Record exceptions in [`config/jp/compilers.mk`](config/jp/compilers.mk), with their evidence ([Flags](TOOLCHAIN.md#flags), [Flags and warnings](PORTS.md#flags-and-warnings)).
4. **Update the tables.** Add its placements to each affected binary's `splits.txt` and its names to `symbols.txt`; shorten or remove the old writer's rows. Split what's left of a `gen/` range into rows at each remaining run's start, and update its definitions in `data.txt`, using the bytes and the code that reads them as evidence ([Generated ranges](TOOLCHAIN.md#generated-ranges)). If `1ST_READ.BIN` takes a name from another image, record the provider in `config/jp/1st_read/imports.txt`. Update `uses.txt` or `census.txt` only when the evidence calls for it ([Imports and the census](PORTS.md#imports-and-the-census)). Where fill and alignment don't settle an object boundary, record the evidence beside its row ([Seams in the tables](TOOLCHAIN.md#seams-in-the-tables)).
5. **Build with the disc.** The build fails if a stored byte is left unwritten or written twice. A source importing data needs an offset table first; `make offsets` writes it on x86-64 Linux ([Stub and full builds](TOOLCHAIN.md#stub-and-full-builds)).
6. **Record the new linked sources' hashes.** Once every binary builds, `sums` lists the linked sources missing from `config/jp/SHA256SUMS` and the lines for sources that aren't built. Remove those lines, and add each missing one:

   ```sh
   sha256sum LINK >> config/jp/SHA256SUMS
   LC_ALL=C sort -k 2 -o config/jp/SHA256SUMS config/jp/SHA256SUMS
   ```

   If a source keeps its path but its linked bytes change, update its existing linked and stub hashes as well, with an explanation ([What passing means](#what-passing-means)). Then run `make` again to check the lines.

7. **Run the [checks](#checks).**

## Writing for this tree

SHC compiles the game's matching C as C89 and uses declaration order when it lays out data ([C for SHC](TOOLCHAIN.md#c-for-shc)). The Dreamcast port compiles non-matching C as GNU C17; the PC port builds the game's C in its native slice as GNU C89 under Clang. [Switches](PORTS.md#switches) gives the rules for code shared with these ports.

A comment says what the code can't: at a declaration, its contract; in the code, a reason, a precondition, a unit, a sentinel, an invariant or an exception. It doesn't narrate the statements, or claim an intent that the bytes don't show. In C, a comment is `/* */`, lowercase, in the present tense, with no closing period; names, instructions and registers keep their case:

```c
/* a stub build's zero body would make an array declared [] one element
 * long. the extent stays in the declaration, so both builds lay it out alike */
```

An odd construct kept for the match, a bug that the game shipped with, or assembly kept as assembly gets a tag ([TAGS.md](TAGS.md)).

`make format` formats the C, and the engine's C++, in place and keeps each file's include order; run `make check` after it, since even a mechanical edit can move SHC's output. clangd and clang-tidy read `compile_flags.txt`, and `make stub-includes` writes the stub `.inc` files that they need. Clang doesn't target SH-4, so the flags use `i686-unknown-none-elf`. On both targets, `int`, `long` and pointers are 32 bits.

### Where sources live

| Code | Directory |
|---|---|
| The main executable's SDK libraries and C runtime | `sdk/` |
| The movie player's own SDK libraries | `modules/movie/sdk/` |
| The loader's own SDK libraries | `loader/sdk/` |
| The events' shared C runtime | `events/shared/sdk/` |

The events' `r_ftou.src` and `r_utof.src` are exceptions, under `sdk/runtime/`. A source that several binaries share stays in one place, and each binary's table places it.

SDK sources follow their members' names. Drop a whole member's trailing `_` (`njControl_.obj` becomes `sdk/ninja/njControl.c`), and replace a runtime member's leading `__` with `r_` (`__divls.obj` becomes `r_divls.src`). The exceptions:

- `events/shared/sdk/_calcfpow.c` takes its function's name; the member is `_calcfpo.obj`.
- Identical single-precision functions take the name that their importer needs: ADX imports `cos`, so the source is `sdk/runtime/cos.c`.
- Sound and ADX members missing from SDK 1.20J take their 1.30J `sg_sd` and `sofdec` names, such as `sd_memblk_dma_transfer.c` and `adx_tlk2.c`.
- Code behind the `uf Ver 1.04` banner takes Shinobi 1.42's member names, such as `sg_playtime.c`.
- SDK 1.30J's Kamui members of `ninja.lib` stay in `sdk/ninja/`, with `_kamui_lib` names.

Source paths can't contain `-`, and file names take one dot ([Running SHC](TOOLCHAIN.md#running-shc)).

## What passing means

`config/jp/SHA256SUMS`, what counts as code, the splice rules and `config/jp/kept.txt` decide what the matching build accepts. The Dreamcast port also relies on its import, census, declaration and ABI tables ([PORTS.md](PORTS.md)); the PC build relies on its recorded stubs and source boundaries ([ENGINE.md](ENGINE.md)). Changing these rules or their exceptions deserves its own review.

Never update a hash to accept a mismatch. An original file's hash changes only with corrected input evidence. A linked source's or stub build's hash changes only with an explained change, recorded once `make` matches every binary that places the source.

| Change | Evidence |
|---|---|
| An original file's hash, or a new original input | The corrected disc input and where it came from, or the code that reads a newly tracked file. Never a rebuilt file's hash. |
| A linked source's or stub build's hash | Why its bytes changed, and the full matching build passing. |
| What counts as code | `make progress`'s totals and each affected binary's code counts from `make V=1`, before and after. |
| The splice rules | A splice that the change turns from pass to fail or fail to pass, and every binary's `make V=1` counts before and after. |
| A row of `config/jp/kept.txt` | What the word is, read from the bytes, and why no name fits. |
| An import, hand-off or `uses.txt` row | Which image supplies the name, and which code loads or uses it; for a hand-off, the code that loads the file and starts it. |
| A `census.txt` row or `vouched` in `data.txt` | What the word represents, and what the code that reads it establishes about its address or value. |
| A `config/declarations.txt` row or a `CONTRACTS` entry | For a declaration, why GCC still gives the image's value or the game never uses it; for a contract, how GCC's callers meet it or what shows that they never call the function. |
| A `config/parts.txt` row | What the source belongs to, and what a game step can read from its output ([Numbers](ENGINE.md#numbers)). |
| A `config/asms.txt` row | What the statement's instructions do that the rule can't read, or what the fix costs in the compiled code ([SHC's C under GCC](PORTS.md#shcs-c-under-gcc)). |
| An `engine/native/stubs.txt` row | What the symbol does on the console, what uses it, and why the host may replace it or can't support it. |

`make V=1 -W tools/splice.py` splices every binary again and prints its counts. Only the counts you mean to change should differ. [Accounting](TOOLCHAIN.md#accounting) defines what each count measures.
