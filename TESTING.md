# Testing

Run `make test` and `make lint` on x86-64 Linux or macOS. Both work without a disc. On macOS use `gmake`. See [Requirements](README.md#requirements) for the common tools and [Regions](README.md#regions) for the supported discs.

## Host tests

`make test` runs the [Python suite](tests) and verifies the vendored tools against [their recorded hashes](tools/SHA256SUMS). It needs Git and a C compiler. Some tests compile small programs against the game’s C. Others use the SH-4 toolchain when available. Set `SH_ELF` to require the tools at a particular path.

To run one module, use its name without `.py`. The [weld test](tests/player/weld.c) suspends the player as the train to Mystic Ruins does. It lets the [task system](src/system/task.c) unload the field so the test can catch a skipped cleanup.

```sh
PYTHONPATH=tools:tests python3 -m unittest -v test_weld
```

`make lint` checks formatting, C diagnostics, assembly sources, [source tags](TAGS.md#what-lint-checks), [region guards](TOOLCHAIN.md#regions), [build switches](GCC.md#switches), [GNU assembly](GCC.md#gnu-assembly) and [SH4ZAM calls](GCC.md#sh4zam-and-the-runtime). `make review` lists the `@asm open` tags and counts the assembly tags by kind.

The first `make lint` or `make format` installs pinned clang-format and clang-tidy wheels in a Python virtual environment. It needs `curl`, Python’s `ensurepip` (`python3-venv` on Debian and Ubuntu) and pip 20.3 or later. Clang reads placeholder data and skips SH-4 inline assembly. SHC compiles the matching build.

## Matching build

These commands run on x86-64 Linux with [SHC and wibo](TOOLCHAIN.md#running-shc). Pass the same `REGION` to each command.

| Command | Disc | What it checks |
|---|---|---|
| `make check` | No | Linked source hashes, import definitions, offset tables, code accounting and the README figures |
| `make` | Yes | Every binary against the selected disc, including PRS compression |
| `make relink` | Japan | Each binary linked in one pass, compared byte for byte with its [splice](TOOLCHAIN.md#build-model) |
| `make shift` | Japan | Each whole link at two shifted addresses, with a reason in [`kept.txt`](config/jp/kept.txt) for each unchanged word whose value lies inside the image’s span |

For sources that import data, `make check` uses [placeholders](TOOLCHAIN.md#stub-and-full-builds). Only the full build checks the imported data and [generated ranges](TOOLCHAIN.md#generated-ranges). Use `make offsets` to regenerate the offset tables and `make progress` to update the [README figures](README.md#matching-progress).

The [whole link](TOOLCHAIN.md#whole-link-and-shift-test) can still resolve a name at its recorded address if no object defines it. Run `make relink V=1 -W tools/relink.py` to list those names. The shift test moves one image at a time. An address in another image stays the same whether the code uses a symbol or a literal.

## GCC build

The first build installs the [SH-4 toolchain](GCC.md#toolchain) and fetches SH4ZAM.

| Command | Input | Result |
|---|---|---|
| `make dc-check` | No disc | Compile the objects that need no disc data, check imports and offsets, and write `build/dc/check.txt` |
| `make dc-stubs` | No disc | Run `dc-check` and compile the remaining sources with placeholder initializers |
| `make dc` | Extracted files or GDI | Check [disc data](GCC.md#content), link each image and verify [RAM limits](GCC.md#memory-contract-and-disc) |
| `make dc-disc` | GDI and tracks | Write the disc and read back every replacement against the manifest |

Run `make dc-stubs` in its own Make invocation. Its extra objects stay out of `check.txt`. The next disc build recompiles them with the actual data.

To compare `check.txt` across hosts, use the same commit, checkout path and `SH_ELF` setting. The file covers the disc-independent objects, `libsh4zam.a`, `libdivide.a`, `libgcc.a` and two files compressed by prskit. It excludes the host tools and the final link.

The [import check](GCC.md#imports-and-the-census) uses the loader’s stage tables and `uses.txt` to identify which image supplies a name. Two images can use the same address. Review the provider when changing a row. The address census recognizes literals and simple expressions. It can miss an address computed at runtime.

[`test_sh4.py`](tests/test_sh4.py) runs selected routines on the [SH-4 instruction model](tests/sh4.py). When both `orig/1ST_READ.BIN` and `build/dc/link/1st_read/final.elf` exist, it compares them using [Japan’s symbol table](config/jp/1st_read/symbols.txt) for the disc executable. The addresses are wrong for US and European discs. For Japan, rerun `make dc` after changing game code. The test reads the existing link.

### Comparing releases

This command shows which stage each release pairs with Tails’ Egg Walker flag.

```sh
for region in jp us eu; do
    python3 tools/regions.py --view "$region" src/progress/progress.c | grep FLAG_TAILS_CLEAR_EGGMOBILE2
done
```

Japan pairs the flag with `STAGE_EGGMOBILE3`. US and Europe use `STAGE_EGGMOBILE2`, the boss Tails fights. In Japan, a [Station Square hint](modules/adv00/people.c) reads that flag. [Tails’ story](modules/adv00/script_tails_highway.c) checks `stage_cleared` separately.

`--view` selects the region. Check [`NONMATCHING`](GCC.md#switches) separately to see whether the [GCC build](GCC.md#gameplay-fixes) already fixes the problem.

For [upgrade saves](GCC.md#saving-an-upgrade), reload after the pickup and after the next checkpoint with Sonic, Gamma and Knuckles. Check both the act and the starting position. [`story_set_next_stage`](src/progress/progress.c) chooses the act for Sonic and Gamma. The field scripts place all three.

## PC and engine

The PC port uses the Japanese disc on x86-64 Linux. Install Python 3.9 or later, a C compiler, Clang, a C++17 toolchain, `readelf`, `nm` and `objcopy`. The first build downloads Vulkan headers, glslang and pl_mpeg.

Run `make pc` before `make native` or `make play`. For a window, install Vulkan and SDL3 before building. If `pkg-config --libs sdl3` can’t find SDL3, the [build](engine/mk/replay.mk) supports only headless runs.

| Command | What it runs |
|---|---|
| `make engine-test` | C17 and C++17 clients of the [engine ABI](ENGINE.md#c-abi), runtime, math and backend tests. No disc required. Some tests also use SDL3, SH4ZAM or `SH_ELF`. |
| `make pc` | The build of [`play`](ENGINE.md#native-game) from the disc |
| `make native` | A headless run for 600 vertical blanks targeting Emerald Coast act 1, plus a startup check with required symbols stripped. Requires `strip`. |
| `make play` | Emerald Coast in a window, without the default VMU |
| `build/engine/native/play` | The menus with [player settings and a VMU](ENGINE.md#starting-the-game) |

## Continuous integration

[GitHub Actions](.github/workflows/check.yml) runs `make check`, `make lint` and `make dc-stubs` for all three releases. The [regional builds](.github/region.sh) compile with both stock audio and [AICAflow](GCC.md#aicaflow). The Japanese build also runs the host, SH-4 and engine tests. CI has no disc.

## Acceptance

Run `make accept` on a clean checkout with the selected region’s GDI and tracks. It runs `lint`, `all`, `check`, `dc-disc` and `test` with stock audio. Japan adds `dc-check`, `dc`, `pc`, `native` and `engine-test`. Run `relink`, `shift` and alternate audio builds separately.

`build/accept.txt` records the commit, region, checks, counts and file hashes. Run this command to check the recorded hashes against the files.

```sh
sed -n 's/^sum *//p' build/accept.txt | sha256sum -c -
```

`make accept` stops short of booting the disc. For a gameplay change, include the stage, character and steps you tried on a Dreamcast or in `make play`.
