<div align="center">
  <img src=".github/logo.svg" alt="Sonic Adventure" width="180">
  <h1>sonic adventure</h1>
  <p align="center">
    Complete matching decompilation of <em>Sonic Adventure</em> with enhanced ports
    <br />
    <a href="#read-on"><strong>Explore the docs »</strong></a>
    <br />
    <br />
    100% Matching
    ·
    Dreamcast 60 fps &amp; 16:9
  </p>
  <p align="center">
    <a href="https://github.com/reshaped/sonic-adventure/releases"><img src="https://img.shields.io/github/v/release/reshaped/sonic-adventure?include_prereleases&amp;color=brightgreen" alt="Release"></a>
    <a href="TOOLCHAIN.md#accounting"><img src="https://img.shields.io/badge/matching-100%25-brightgreen" alt="100% Matching"></a>
    <a href="https://github.com/reshaped/sonic-adventure/actions/workflows/check.yml"><img src="https://img.shields.io/github/actions/workflow/status/reshaped/sonic-adventure/check.yml?label=CI" alt="CI"></a>
    <a href="#license"><img src="https://img.shields.io/badge/tools%20%26%20engine-MIT-blue" alt="Tools &amp; engine: MIT"></a>
    <a href="https://github.com/reshaped/sonic-adventure/stargazers"><img src="https://img.shields.io/github/stars/reshaped/sonic-adventure?style=flat" alt="Stars"></a>
    <br />
    <img src="https://img.shields.io/badge/C-89%20%7C%2017-informational" alt="C89 | C17">
    <img src="https://img.shields.io/badge/C%2B%2B-17-informational" alt="C++17">
    <img src="https://img.shields.io/badge/platforms-Dreamcast%20%7C%20Linux-orange" alt="Platforms: Dreamcast | Linux">
  </p>
</div>

The first complete matching decompilation of a retail Dreamcast game, including all of the Katana SDK code it links: *Sonic Adventure* for the Dreamcast, supporting the Japanese (HDR-0001 v1.007), US (MK-51000 v1.005) and European (MK-51000-50 v1.003) releases from one shared codebase ([Regions](#regions)).

<!-- progress -->
**100% of the game's code builds from source, byte for byte.**

| | Binaries | Code bytes | C\* | Assembly |
|---|---:|---:|---:|---:|
| Main executable | 1 | 1,090,074 | 95.5% | 4.5% |
| SDK libraries | | 779,826 | 89.4% | 10.6% |
| Stages | 15 | 1,100,478 | 100.0% | 0% |
| Bosses | 11 | 331,606 | 100.0% | 0% |
| Fields and Chao | 12 | 507,358 | 99.9% | 0.1% |
| Events | 204 | 1,947,476 | 100.0% | 0% |
| Menus and system | 4 | 63,640 | 99.9% | 0.1% |
| **All** | **247** | **5,820,458** | **97.7%** | **2.3%** |

*\*SHC's assembly for 14 of the C sources matches once [shckit](https://github.com/reshaped/shckit) patches it ([Patched R10](TOOLCHAIN.md#patched-r10)). [Accounting](TOOLCHAIN.md#accounting) explains the percentages.*

Most of the remaining assembly is handwritten, not compiled from C. Compiler analysis and original symbol names provide [evidence](TAGS.md#assembly) of handwritten origins for much of its instructions and data.
<!-- /progress -->

## Regions

The default release is Japan (`REGION=jp`). For US 1.005 or Europe 1.003, add `REGION=us` or `REGION=eu` to each invocation of `make`, `make check`, `make progress`, `make offsets`, `make accept`, `make lint`, `make dc`, `make dc-disc` or `make dc-check`. All three releases compile from the same source tree, using per-region tables under `config/<region>/` and `offsets/<region>/` ([Regions](TOOLCHAIN.md#regions)). `build/` and `orig/` hold one region at a time. To switch releases in one checkout, run `make clean`. It removes `build/` but leaves `orig/` alone. For a build that needs the disc, start with only the new release's inputs in `orig/`: extraction won't replace files already there. A separate checkout works too. `make relink`, `make shift` and the PC port currently support only the Japanese release (`REGION=jp`).

<details>
<summary>US 1.005</summary>

<!-- progress us -->
**100% of the game's code builds from source, byte for byte.**

| | Binaries | Code bytes | C\* | Assembly |
|---|---:|---:|---:|---:|
| Main executable | 1 | 1,029,794 | 95.2% | 4.8% |
| SDK libraries | | 673,769 | 88.8% | 11.2% |
| Stages | 15 | 1,051,110 | 100.0% | 0% |
| Bosses | 11 | 315,108 | 100.0% | 0% |
| Fields and Chao | 12 | 486,516 | 99.9% | 0.1% |
| Events | 205 | 2,091,682 | 100.0% | 0% |
| Menus and system | 4 | 81,994 | 99.9% | 0.1% |
| **All** | **248** | **5,729,973** | **97.8%** | **2.2%** |

*\*SHC's assembly for 6 of the C sources matches once [shckit](https://github.com/reshaped/shckit) patches it ([Patched R10](TOOLCHAIN.md#patched-r10)). [Accounting](TOOLCHAIN.md#accounting) explains the percentages.*

Most of the remaining assembly is handwritten, not compiled from C. Compiler analysis and original symbol names provide [evidence](TAGS.md#assembly) of handwritten origins for much of its instructions and data.
<!-- /progress -->

</details>

<details>
<summary>Europe 1.003</summary>

<!-- progress eu -->
**100% of the game's code builds from source, byte for byte.**

| | Binaries | Code bytes | C\* | Assembly |
|---|---:|---:|---:|---:|
| Main executable | 1 | 1,029,602 | 95.2% | 4.8% |
| SDK libraries | | 673,769 | 88.8% | 11.2% |
| Stages | 15 | 1,051,110 | 100.0% | 0% |
| Bosses | 11 | 315,108 | 100.0% | 0% |
| Fields and Chao | 12 | 486,484 | 99.9% | 0.1% |
| Events | 205 | 2,091,682 | 100.0% | 0% |
| Menus and system | 4 | 81,674 | 99.9% | 0.1% |
| **All** | **248** | **5,729,429** | **97.8%** | **2.2%** |

*\*SHC's assembly for 6 of the C sources matches once [shckit](https://github.com/reshaped/shckit) patches it ([Patched R10](TOOLCHAIN.md#patched-r10)). [Accounting](TOOLCHAIN.md#accounting) explains the percentages.*

Most of the remaining assembly is handwritten, not compiled from C. Compiler analysis and original symbol names provide [evidence](TAGS.md#assembly) of handwritten origins for much of its instructions and data.
<!-- /progress -->

</details>

## Build

The matching build and PC game run on x86-64 Linux. The matching build is tested there with GNU make 4.3 and Python 3.8. macOS supports `make dc`, `make dc-disc`, `make dc-check`, `make test`, `make lint` and `make format`, tested on Apple silicon with macOS 26.6, GNU make 4.4.1 and Xcode's Python 3.9.6. The Dreamcast port reads disc data at offsets that the matching build records and checks on Linux ([Stub and full builds](TOOLCHAIN.md#stub-and-full-builds)).

On macOS, install Xcode's command-line tools. Apple's `make` is 3.81; install a newer GNU make with Homebrew:

```sh
brew install make
```

Homebrew installs it as `gmake`. Run the macOS goals listed above with `gmake` from a native terminal, not under Rosetta 2.

The builds need a C compiler (`cc` by default, or set `CC`), `sha256sum` and `cmp`. The matching build also needs `timeout`; its first run downloads wibo and the releases of Hitachi's SHC that the region's build uses. The Dreamcast port builds its GCC toolchain on first use and needs `c++`. Downloads need `curl` and `tar`, with `gzip` or `xz` where `tar` uses them. The first `make lint` or `make format` installs pinned clang-format and clang-tidy wheels into a Python venv, requiring `curl`, Python's `ensurepip` (`python3-venv` on Debian and Ubuntu) and pip 20.3 or later. The wheels support x86-64 Linux and macOS. Downloads are checked against [`tools/SHA256SUMS`](tools/SHA256SUMS) before installation.

Bring your own disc: Japanese 1.007 (`HDR-0001`), US 1.005 (`MK-51000`) or European 1.003 (`MK-51000-50`). None of the disc's files are in this repository. Put your disc's `.gdi` and tracks in `orig/`, or extract its files there with their original paths. All three releases need `1ST_READ.BIN`. Japan also needs `LOADER.BIN`. The directory is `SONICADV/` for Japan and the US, `SONICAD/` for Europe. Then:

```sh
make              # rebuild every binary and check it against your disc (add REGION=us or REGION=eu)
make check        # check the linked sources without the disc
make dc           # build the port with GCC, in build/dc/ (add REGION=us or REGION=eu)
make dc-disc      # build a disc of the port, in build/dc/disc/ (add REGION=us or REGION=eu)
make dc-check     # build the disc-independent port objects and record hashes (add REGION=us or REGION=eu)
make pc           # build the PC game from your disc, in build/engine/ (Japan)
make play         # play the PC game in a window, from Emerald Coast's start (Japan)
```

`make` compiles every binary's code, reads the data its sources declare from your disc, and checks each binary it rebuilds against the original, PRS compression and all. They land under `build/`, at the disc's own paths. `make` checks each extracted game file it uses against [`config/<region>/SHA256SUMS`](TOOLCHAIN.md#hashes). If the file matches another supported release instead, `make` tells you which `REGION` to pass. This is a matching build, so an edit that changes a byte of output fails it.

`make check` doesn't need the disc. It compiles the sources it can check without the disc, using placeholders for imported data where needed, and checks each linked source against its recorded hash. It doesn't build a complete binary. [Checks](CONTRIBUTING.md#checks) says what each goal shows, and `make help` lists them all.

`make dc` builds the sources with GCC 16.2 and links every image anew, under `build/dc/` at the disc's paths. It needs the disc but doesn't need SHC or wibo. Its first run builds binutils and GCC from source ([Toolchain](PORTS.md#toolchain)). The build writes its logs to `build/toolchain/` and removes them on success. `make dc-disc` needs the disc's `.gdi` and its tracks in `orig/`, not its files alone. [The port's features](#the-ports-features) describes what it adds.

`make dc-check` doesn't need the disc or SHC. It builds the port's disc-independent objects and writes `build/dc/check.txt`: hashes of those objects, `libsh4zam.a`, `libdivide.a`, the toolchain's `libgcc.a` and two compression results. Use the same commit, checkout path and `SH_ELF` setting when comparing the file across hosts ([Checks](CONTRIBUTING.md#checks)). Its first run builds the toolchain and fetches SH4ZAM, as `make dc` does.

`make pc` builds the game from your disc, and `make play` runs it in a window. The engine's build goals need Python 3.9 or later; a window needs SDL3 and Vulkan. On an Apple-silicon Mac, first run `brew install llvm aarch64-elf-binutils glslang pkgconf sdl3 molten-vk` ([On a Mac](ENGINE.md#on-a-mac)). [Checks](CONTRIBUTING.md#checks) lists the other host requirements, and [Build goals](ENGINE.md#build-goals) lists the engine's commands.

Run one `make` invocation at a time per checkout; `-j` within it is fine. SHC is a Windows program, and [wibo](https://github.com/decompals/wibo) runs it. SHC sometimes hangs under wibo, so `make` stops a tool after ten minutes. Run the same command again and it carries on. To use tools you already have, set `WIBO`, `R10`, `R26`, `R32`, `V51R03` and `SH_ELF`: [Running SHC](TOOLCHAIN.md#running-shc) and [Toolchain](PORTS.md#toolchain) say what each must hold.

## The port's features

`make dc` adds 16:9, 60 fps, skips for movies and cutscenes, and a performance readout. The game decides when each feature applies; the [engine](ENGINE.md#dreamcast) handles the drawing. The port also adds a [crash screen](#the-crash-screen). You can't turn it off with a pad chord.

| Press, on the first pad | Does |
|---|---|
| Hold L and R, then up | Steps the readout |
| Hold L and R, then right | Turns 16:9 on or off |
| Hold L and R, then down | Turns 60 fps on or off |
| Start during a movie, or while an event holds control outside a demo | Skips it |

The readout, 16:9 and 60 fps start off. The game saves the 16:9 and 60 fps settings, but not the readout. A note shows the new setting for two seconds.

### The readout

From off, the first press shows just FPS in the top-right corner. It counts game pictures over at least half a second. On PC, it doesn't count extra pictures that the backend interpolates or repeats. Press again for frame times, then cache counters, then per-task times (`TASKS`) on Dreamcast, then off ([The readout](ENGINE.md#the-readout)).

### Skips

Start skips any movie; the shipped game skips only the opening. When you skip an event, a black curtain covers the scene while the script runs quickly, so its flags and placements still happen before control returns ([`skip.c`](src/event/skip.c)).

### 16:9

16:9 widens the picture by a third while the Dreamcast still draws at 640 by 480 pixels. Attract demos and recordings stay at 4:3, and the game's visibility tests use the wider view during play ([16:9](ENGINE.md#169)).

### 60 fps

60 fps can split a game frame into two pictures without doubling the game's steps. It applies in play and the fade into it, not in Twinkle Circuit, Sky Chase, the Chao gardens or race, pause, other fades or game over. The PC uses the same split frame ([60 fps](ENGINE.md#60-fps)).

### The crash screen

The Dreamcast port draws its crash report straight into the visible frame buffer.

On an exception or an interrupt that the shipped game leaves to Shinobi's default handler, the port draws the report, names the cause and stops the game.

If the lid opens or the disc changes, the game still returns to the boot ROM. For other failures to open or read a required file, the port draws the report with the file's name and stops. The PC game prints the failure and ends its run.

A vblank watchdog flags a hang after 1,800 vblanks (30 seconds at 60 Hz) without a frame end or flip request, backed by a priority-15 TMU2 stall watchdog that still fires when interrupts are masked up to level 14 (`SR.BL` clear and `SR.IMASK < 15`).

The report keeps redrawing without halting the game so it can appear over a slow load that recovers. If the picture freezes with repeating audio and no report appears, the game likely stopped with `SR.BL` set, stalled at interrupt mask level 15, or took a manual reset ([Crash screen](ENGINE.md#crash-screen)).

## How the matching build works

- Each binary has two main tables in its region's directory of `config/`: `splits.txt` places each source's sections at their original addresses, and `symbols.txt` names addresses that the code refers to. A binary with data that no source holds has a third, `data.txt`, which types that data ([Generated ranges](TOOLCHAIN.md#generated-ranges)).
- Each source compiles with a release of Hitachi's SHC 5.0 or 5.1 and flags chosen to reproduce its bytes. Some sources require documented assembly patches or grafts to achieve a match ([Releases](TOOLCHAIN.md#releases)). Shared sources compile once and link at each binary's original addresses.
- Each binary is rebuilt from compiled source, explicitly declared disc data and linker fill. Any unaccounted-for byte fails the build.
- For PRS files, the original is decompressed before the byte check and the rebuilt image is compressed afterward. Every binary that `make` rebuilds is checked against the original.

Matching binaries establish identical output, not the original source text or build settings.

## The binaries

*Sonic Adventure* isn't one binary. Its main executable, `1ST_READ.BIN`, stays in memory, and 246 overlays take turns beside it, among them the stages, the bosses, the fields, the Chao gardens, the menus, the movie player and the story's scenes. Even Sonic's opening scene in Station Square, `EV0001`, is an overlay of its own. [Images](TOOLCHAIN.md#images) maps where each one loads.

## Layout

```text
src/       the main executable
sdk/       the main executable's SDK libraries and C runtime, and two of the events' runtime helpers
modules/   stages, bosses, fields, Chao, menus and the movie player
events/    the story's scenes, and the code they share
loader/    the hand-off to Dream Passport
engine/    the portable engine, Dreamcast and PC backends, game adapter and native runner
config/    image and motion tables, compiler and port settings, source boundaries and fixed-address exceptions
offsets/   disc data offsets for the GCC Dreamcast port and the PC game
tools/     the build's tools: its own, vendored and downloaded
tests/     tests for the tools, builds and ports
```

## Contributing

Contributions are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) says what helps, and follows one source from its placement table to the checked binary.

## Read on

- [TOOLCHAIN.md](TOOLCHAIN.md) documents the build, compiler releases, disc data and accounting.
- [PORTS.md](PORTS.md) documents the non-matching code and the Dreamcast port's compiler and link.
- [ENGINE.md](ENGINE.md) documents the portable engine, game adapter, and Dreamcast and PC backends.
- [TAGS.md](TAGS.md) defines the source annotations and their evidence requirements.
- [prskit](https://github.com/reshaped/prskit), [gdi](https://github.com/reshaped/gdi) and [shckit](https://github.com/reshaped/shckit) are companion tools for PRS compression, disc extraction, and SHC assembly analysis and patching.

## Acknowledgements

Special thanks to some amazing engineers:

- [Falco Girgis](https://github.com/gyrovorbis/sh4zam), creator of SH4ZAM, wrote and upstreamed hand-tuned SH-4 assembly for the Dreamcast port, tested and profiled on hardware, and supported this project every step of the way.
- [wibo](https://github.com/decompals/wibo), by decompals, runs Hitachi's Windows toolchain on Linux. It makes the matching build possible.
- [decomp.me](https://decomp.me) maintains the [compiler archive](https://github.com/decompme/compilers) that holds the SHC releases this build downloads.
- [sh4_fpu_approx.h](https://gist.github.com/skmp/4bd7b38149fc455978b5104201573236) by Stefanos Kornilios Mitsis Poiitidis for bit-exact SH-4 FPU math.
- [MAME](https://github.com/mamedev/mame)'s AICA emulation by ElSemi, Deunan Knute and R. Belmont for the PC port's sound tables.
- [pl_mpeg](https://github.com/phoboslab/pl_mpeg) by Dominic Szablewski for the MPEG-1 decoder in the PC port's movie player.

## License

The Makefile, `dc.mk`, `config/*/compilers.mk`, `config/gcc.mk`, `config/dreamcast.mk` and the files committed to `.github/`, `engine/`, `tools/` and `tests/` are under the [MIT license](tools/LICENSE), except where a file carries its own notice. This MIT license doesn't cover the rest of the repository.

This project isn't affiliated with or endorsed by SEGA.
