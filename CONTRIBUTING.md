# Contributing

Contributions are welcome! There’s plenty of logic in the game we’d like to understand better.

A better name, a comment that explains unusual behavior, or a clearer way to write a function that already matches is worth sharing. If you’d like to work on the reconstruction, `make review` lists the [assembly](TAGS.md#assembly) tagged `@asm open`.

The [build instructions](README.md#build) cover the first build. If you’re unsure how to approach a change, open an issue or a draft pull request with what you have.

## Sending a change

Send pull requests against `main` with one change per commit. Say what changed, which releases it affects, how you tested it and what’s still uncertain. A sentence or two is plenty for a small fix.

For a [gameplay fix](GCC.md#gameplay-fixes), give the character, stage and steps to reproduce it. If another release already gets it right, point to the code that makes the difference. Call out changes to [verification rules](#what-passing-means) separately.

By sending a pull request, you dedicate whatever rights you hold in your change to the public domain under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Never commit disc files or anything the build extracts from them.

## Checks

Start with [`make test` and `make lint`](TESTING.md#host-tests). Both work without a disc. Run the additional checks for each build your change affects.

| Change | Checks |
|---|---|
| Matching sources, tables or tools | [`make check`](TESTING.md#matching-build) without a disc, then `make` with each affected disc before merging |
| GCC build | [`make dc` and `make dc-disc`](TESTING.md#gcc-build) |
| PC port | [`make pc` and `make native`](TESTING.md#pc-and-engine) |
| Engine | [`make engine-test`](TESTING.md#pc-and-engine) |

A change confined to `NONMATCHING` code can skip the matching build. If you don’t have the disc, open a draft and say which checks you ran.

## One source, end to end

Windy Valley (`STG02`) and Red Mountain (`STG05`) share three camera functions in [`camera_sweep.c`](modules/stg05/camera_sweep.c). The Japanese build compiles the file once. Each stage links it at a different address.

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

These commands build both copies and check their hashes without a disc.

```sh
make -W modules/stg05/camera_sweep.c build/stg02/modules/stg05/camera_sweep.bin build/stg05/modules/stg05/camera_sweep.bin
grep 'modules/stg05/camera_sweep.bin$' config/jp/SHA256SUMS | sha256sum -c -
```

`-W` treats the source as modified, so make compiles it again. Both lines should end in `OK`.

With the files extracted under `orig/SONICADV/`, you can compare both rebuilt stages with the originals.

```sh
make build/SONICADV/STG02.PRS build/SONICADV/STG05.PRS
cmp build/SONICADV/STG02.PRS orig/SONICADV/STG02.PRS
cmp build/SONICADV/STG05.PRS orig/SONICADV/STG05.PRS
```

`cmp` prints nothing when the files match. If a byte from `camera_sweep.c` differs from the disc’s, the splicer stops the build and reports the address.

```text
splice: modules/stg05/camera_sweep.c: its byte at 0x0c903460 differs from the disc's
```

Check the source and its rows. Never [change a hash](#what-passing-means) to accept a mismatch.

## Adding a source

The matching build already accounts for every byte. Adding a source means taking over bytes from an existing object, a generated range or linker fill. These examples use Japan’s tables.

1. **Find the bytes.** Look them up in [`splits.txt`](TOOLCHAIN.md#image-tables). For an object or a generated range, run `grep -l '^WRITER ' config/jp/*/splits.txt` with the owner’s path in place of `WRITER`. A generated range belongs to one image, so look for copies in other images separately. For linker fill, check [what justifies the gap](TOOLCHAIN.md#fill).
2. **Write the whole object.** Include every section in [declaration order](TOOLCHAIN.md#c-for-shc). Check [alignment and fill](TOOLCHAIN.md#objects).
3. **Choose the compiler.** Most sources use the defaults for their kind of code. Record exceptions and the evidence for them in [`compilers.mk`](config/jp/compilers.mk). Both the [SHC](TOOLCHAIN.md#flags) and [GCC](GCC.md#flags-and-warnings) builds use it.
4. **Update each image.** Add placements to `splits.txt` and names to `symbols.txt`. Shorten or remove any placements they replace. Split any remaining [generated ranges](TOOLCHAIN.md#generated-ranges) at the start of each run and update `data.txt`. Explain any [uncertain boundaries](TOOLCHAIN.md#seams-in-the-tables) beside the rows.
5. **Check imports.** If `1ST_READ.BIN` takes a name from another image, record the provider in `config/jp/1st_read/imports.txt`. See [Imports and the census](GCC.md#imports-and-the-census) for `uses.txt` and `census.txt`.
6. **Build with the disc.** If the source imports data, run [`make offsets`](TOOLCHAIN.md#stub-and-full-builds) first on x86-64 Linux. Run `make`. The build catches missing and overlapping bytes.
7. **Record the hashes.** Once the binaries match, `sums` lists missing and obsolete entries in `config/jp/SHA256SUMS`. Remove obsolete entries and add each new linked file, substituting its path for `LINK`.

   ```sh
   sha256sum LINK >> config/jp/SHA256SUMS
   LC_ALL=C sort -k 2 -o config/jp/SHA256SUMS config/jp/SHA256SUMS
   ```

   If a linked source or stub build kept its path but its bytes changed, [explain why](#what-passing-means) and update its hash. Run `make` again, then the other [checks](#checks) for your change.

## Writing for this tree

SHC compiles the matching C as C89. GCC uses GNU C17 on Dreamcast. Clang compiles the PC game as GNU C89. See [Switches](GCC.md#switches) for code shared across builds.

Use comments for things a reader can’t infer from the statements, like a unit, a precondition or the reason for an unusual check. Write C comments in lowercase and present tense, with no closing period. Keep the case of names, instructions and registers.

```c
/* a stub build's zero body would make an array declared [] one element
 * long. the extent stays in the declaration, so both builds lay it out alike */
```

[Source tags](TAGS.md) mark compiler workarounds, bugs in the original game and assembly.

`make format` formats C and engine C++ in place, preserving include order. Run `make check` afterward. Even a formatting change can move SHC’s output.

clangd and clang-tidy read `compile_flags.txt`. Use `make stub-includes` to write the placeholder `.inc` files. Clang uses `i686-unknown-none-elf` here because it lacks an SH-4 target. Both targets have 32-bit `int`, `long` and pointers.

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

`config/jp/SHA256SUMS`, what counts as code, the splice rules and `config/jp/kept.txt` decide what the matching build accepts. The [GCC build](GCC.md) also uses import, census, declaration and ABI tables. The [PC port](ENGINE.md#native-game) relies on recorded stubs and source boundaries. Changing these rules or their exceptions deserves its own review.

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
| A `config/asms.txt` row | What the statement's instructions do that the rule can't read, or what the fix costs in the compiled code ([SHC's C under GCC](GCC.md#shcs-c-under-gcc)). |
| An `engine/native/stubs.txt` row | What the symbol does on the console, what uses it, and why the host may replace it or can't support it. |

`make V=1 -W tools/splice.py` splices every binary again and prints its counts. Only the counts you mean to change should differ. [Accounting](TOOLCHAIN.md#accounting) defines what each count measures.
