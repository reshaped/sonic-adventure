<div align="center">
  <img src=".github/logo.svg" alt="Sonic Adventure" width="180">
  <h1>sonic adventure</h1>
  <p align="center">
    A matching decompilation of <em>Sonic Adventure</em> for the Sega Dreamcast
    <br />
    <a href="#build">Build</a> · <a href="#controls">Controls</a> · <a href="GCC.md#gameplay-fixes">Gameplay fixes</a> · <a href="#guides">Guides</a>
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

*Sonic Adventure* is the first retail Dreamcast game with a complete matching decompilation. We rebuilt the Japanese, US and European releases byte for byte, right down to the Katana SDK code they use.

At 30 fps, the original game normally updates Sonic twice per frame in Emerald Coast. [We draw both steps](ENGINE.md#60-fps). That’s up to **60 fps** in **16:9** on a Dreamcast.

## Build

Put your disc’s `.gdi` and tracks in [`orig/`](orig).

### GCC build

Build on **x86-64 Linux or macOS**. On a Mac, [install GNU Make](#requirements) and use `gmake`.

| [Japan 1.007](config/jp/SHA256SUMS) | [US 1.005](config/us/SHA256SUMS) | [Europe 1.003](config/eu/SHA256SUMS) |
|---|---|---|
| HDR-0001 | MK-51000 | MK-51000-50 |
| `make dc-disc` | `make dc-disc REGION=us` | `make dc-disc REGION=eu` |

Copy the `.gdi` and tracks from `build/dc/disc/` to your optical drive emulator.

The first build compiles [GCC 16.2](GCC.md#toolchain) and fetches [SH4ZAM](https://github.com/gyrovorbis/sh4zam). For the game files alone, use `make dc`.

### Matching build

Run `make` on **x86-64 Linux** to rebuild the original binaries under `build/`. The build fails if even one byte differs from the disc, including in [compressed files](TOOLCHAIN.md#build-model).

Install `timeout` alongside the [common tools](#requirements). Make downloads [Hitachi’s SHC compilers](TOOLCHAIN.md#releases) and [wibo](https://github.com/decompals/wibo). If SHC hangs under wibo, the build stops it after ten minutes. Run the same command again to pick up where it left off.

Without a disc, [`make check`](TESTING.md#matching-build) checks the linked outputs it can build against their recorded hashes.

### PC port

On **x86-64 Linux**, use the Japanese disc and install the [PC build tools](TESTING.md#pc-and-engine), SDL3 and Vulkan. The game opens at the menus and saves to a [local VMU](ENGINE.md#starting-the-game).

```sh
make pc
build/engine/native/play
```

After `make pc`, `make play` jumps straight to Emerald Coast without loading your usual VMU.

### Requirements

All builds use GNU Make 4.3 or later, a C compiler, `sha256sum` and `cmp`. Use Python 3.8 or later for Dreamcast and 3.9 or later for PC. The GCC build also needs a C++ compiler. Downloads use `curl` and `tar` with gzip and xz. The build checks downloads against [`tools/SHA256SUMS`](tools/SHA256SUMS).

On macOS, install Xcode’s command line tools and run `brew install make`. On Apple silicon, use a native terminal.

Run one `make` command at a time per checkout. Use `-j` to build in parallel.

### Regions

Both Dreamcast builds default to Japan. For a US or European disc, pass `REGION=us` or `REGION=eu` to each build command.

**Switching regions?** Use a separate checkout or run `make clean` and replace the contents of `orig/`. Cleaning removes `build/` and leaves `orig/` alone. Extraction skips files that already exist.

<details>
<summary>Building from extracted files</summary>

`make` and `make dc` also accept files extracted into `orig/` at their original paths. All releases need `1ST_READ.BIN`. Japan also needs `LOADER.BIN`. The game directory is `SONICADV/` for Japan and the US, `SONICAD/` for Europe.

`make dc-disc` needs the `.gdi` and tracks to write a disc.

</details>

## Controls

In the GCC build and PC port, hold **L + R** on controller 1 and tap the D-pad.

| D-pad | Action |
|---|---|
| Right | Switch between 4:3 and [16:9](ENGINE.md#169) |
| Down | Toggle [60 fps](ENGINE.md#60-fps) |
| Up | Cycle through the [performance readout](ENGINE.md#the-readout), starting with FPS |

The defaults are 4:3 and the original frame rate. Your save remembers both settings. The readout starts hidden on every boot.

60 fps needs a 60 Hz display mode. Twinkle Circuit, Sky Chase, Chao gardens and races keep their original frame rate.

Press **Start** to skip a cutscene outside a demo. The screen fades to black while the script finishes, so the story picks up in the right place.

You can also skip any movie in the Japanese GCC build and on PC. The US and European builds let you skip only the opening.

If you hit a [crash screen](ENGINE.md#crash-screen), include a photo of the whole screen and your disc version in the issue.

## Matching progress

`1ST_READ.BIN` stays in memory while the game loads stages, bosses, menus and cutscenes alongside it. Even Sonic’s opening scene in Station Square, `EV0001`, gets its own [binary](TOOLCHAIN.md#images).

The tables count [code bytes](TOOLCHAIN.md#accounting). The matching build also checks every byte of data and linker padding.

<details>
<summary>Japan 1.007</summary>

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

</details>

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

## Guides

| Guide | Inside |
|---|---|
| [Contributing](CONTRIBUTING.md) | How to send a change, with an example from Windy Valley and Red Mountain |
| [Testing](TESTING.md) | What you can check with and without a disc |
| [Matching toolchain](TOOLCHAIN.md) | How to reproduce every byte, down to the padding |
| [GCC build](GCC.md) | [Gameplay fixes](GCC.md#gameplay-fixes), regional differences and how the disc comes together |
| [Engine](ENGINE.md) | Follow a frame from controller to screen |
| [Source tags](TAGS.md) | Assembly, compiler workarounds and bugs in the original game |

<details>
<summary>Source tree</summary>

```text
src/       main executable
sdk/       Katana libraries and C runtime
modules/   stages, bosses, adventure fields, Chao, menus and movie player
events/    story scenes and their shared code
loader/    hand-off to Dream Passport
engine/    game adapter, Dreamcast renderer and PC runtime
config/    image layouts, symbols, compiler settings and disc hashes
offsets/   locations of disc data for the GCC build and PC port
tools/     build tools and compilers
tests/     game, SDK and build tests
```

The build uses [gdi](https://github.com/reshaped/gdi) for disc extraction, [prskit](https://github.com/reshaped/prskit) for PRS compression and [shckit](https://github.com/reshaped/shckit) for SHC assembly.

</details>

## Acknowledgements

- [Falco Girgis](https://github.com/gyrovorbis/sh4zam), creator of SH4ZAM, wrote and upstreamed hand-tuned SH-4 assembly for the GCC build, tested and profiled on hardware. Falco supported this project every step of the way.
- [wibo](https://github.com/decompals/wibo), by decompals, runs Hitachi's Windows toolchain on Linux. It makes the matching build possible.
- [decomp.me](https://decomp.me) maintains the [compiler archive](https://github.com/decompme/compilers) that holds the SHC releases this build downloads.
- [sh4_fpu_approx.h](https://gist.github.com/skmp/4bd7b38149fc455978b5104201573236) by Stefanos Kornilios Mitsis Poiitidis for bit-exact SH-4 FPU math.
- [MAME](https://github.com/mamedev/mame)'s AICA emulation by ElSemi, Deunan Knute and R. Belmont for the PC port's sound tables.
- [pl_mpeg](https://github.com/phoboslab/pl_mpeg) by Dominic Szablewski for the MPEG-1 decoder in the PC port's movie player.

## License

The Makefile, `dc.mk`, `config/*/compilers.mk`, `config/gcc.mk`, `config/dreamcast.mk` and the files committed to `.github/`, `engine/`, `tools/` and `tests/` are under the [MIT license](tools/LICENSE), except where a file carries its own notice. This MIT license doesn't cover the rest of the repository.

This project isn't affiliated with or endorsed by SEGA.
