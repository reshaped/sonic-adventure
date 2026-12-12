# Toolchain

The build reconstructs each of the game's binaries from source and disc-derived data, verifies it against the original, and accounts for every byte. Much of the complexity comes from SHC: moving an include can move a variable, and combining two sources can move a literal pool.

[README.md](README.md#build) gives the commands and requirements, [CONTRIBUTING.md](CONTRIBUTING.md) explains how to make a change, and [PORTS.md](PORTS.md) covers the non-matching code and GCC Dreamcast port.

- **How a binary is built:** [Build model](#build-model), [What writes each byte](#what-writes-each-byte), [Regions](#regions).
- **What the numbers measure:** [Accounting](#accounting).
- **Compilers:** [Releases](#releases), [Flags](#flags), [Running SHC](#running-shc), [C for SHC](#c-for-shc), [Assembly sources](#assembly-sources).
- **Binary images:** [Images](#images), [Image tables](#image-tables).
- **Objects:** [Alignment](#alignment), [Fill](#fill), [Literal pools](#literal-pools), [Inlining](#inlining), [Strings](#strings), [Seams in the tables](#seams-in-the-tables).
- **Data from the disc:** [Declared data](#declared-data), [Generated ranges](#generated-ranges).
- **Maintenance:** [Hashes](#hashes), [Tools](#tools).

## Build model

A **binary** is a disc file whose SH-4 code the build reconstructs: `1ST_READ.BIN`, the main executable, or one of the 246 overlays that load beside it. Four overlays also appear on the disc under a second name. A binary's **binary image** is the linked bytes, decompressed where the disc stores the file as PRS. The matching build doesn't write a GDI disc image.

Below, **image** means a binary image or a [motion file](#motion-files), which doesn't contain code. **The disc** means the files under `orig/`. The matching build rebuilds only binaries; the splice, whole link, shift test and accounting exclude motion files.

Each image has a directory under `config/<region>/` with `splits.txt` and `symbols.txt`, plus `data.txt` where it places a `gen/` range ([Image tables](#image-tables)). A **`gen/` range** places data that no source holds: its row names `gen/<image>/d_<address>.c`, which the build writes as C from the disc ([Generated ranges](#generated-ranges)).

Each source that the tables place has a **route**, its compiler configuration. For a C source, [`config/jp/compilers.mk`](config/jp/compilers.mk) gives the SHC release, the flags, whether SHC writes an object or assembly text for asmsh, and any patches to that text ([Releases](#releases), [Flags](#flags)). R32's asmsh assembles `.src` files ([Assembly sources](#assembly-sources)).

From source to checked file:

1. prskit decompresses a `.PRS` binary's original.
2. Each source follows its route to one **object**, containing every section produced by its compilation or assembly.
3. `tools/link.py` links the object at the addresses each image's tables give it, and writes one **linked source** for each image that places the source: `modules/stg05/camera_sweep.c` links to `build/stg02/modules/stg05/camera_sweep.bin` and `build/stg05/modules/stg05/camera_sweep.bin`. `config/jp/SHA256SUMS` records linked source hashes except for `gen/` ranges. The splice checks those ranges' bytes against the original.
4. `tools/splice.py`, the splicer, checks the linked sources, the padding `gen/` ranges declare, and the linker's **fill** between objects against the original, then builds the image from zeros out of those bytes alone ([What writes each byte](#what-writes-each-byte)).
5. prskit compresses the rebuilt image for a `.PRS` binary, and `make` checks the result against the original.

Sources with disc-derived initializers are compiled first with placeholders. The resulting layout locates those initializers in the original binary. A second compile uses the extracted values. Verification permits the two compiles' linked sources to differ only within the declared data, never in code. The build calls an initializer imported whole a **body**, and the two compiles the **stub build** and the **full build** ([Declared data](#declared-data)).

The [Makefile](Makefile) schedules every step. Two `make` invocations that share `build/` can write the same files without waiting for each other, which is why [Build](README.md#build) says to run one make at a time.

`make relink` checks each binary image a second way. [`tools/relink.py`](tools/relink.py) links all its objects in one pass, the **whole link**, and compares the result with the splice byte for byte. A source's own link binds external names at their table addresses. The whole link resolves names defined by its objects and lays out sections from the starts their rows give, or from `tools/images.py` where no row gives one. A difference can expose a wrong fill rule, an object boundary placed wrongly, or a reference resolved elsewhere.

The [section-boundary tables](#section-boundary-tables) must give the same `STARTOF` and `SIZEOF` values in the whole link as in the splice. Where `tools/images.py` fixes a section's end, the whole link reserves the space past its objects up to that end, as a source's own link does when its object starts the section.

Some names that the tables give inside an image aren't defined by any of its objects. The whole link binds them at their table addresses, as individual links do, so it checks those references no further than the splice. One such name, `event_sprite_explosion_texlist`, lies inside `events/shared/sprite.c`'s `event_sprite_texlists`; another, `1ST_READ.BIN`'s `texture_buffer`, names storage that no object holds. The whole link also reserves unowned bss ahead of objects the tables place, keeping their addresses. [`tools/relink.py`](tools/relink.py)'s docstring gives each stand-in; `make relink V=1 -W tools/relink.py` lists them.

`make shift` runs the **shift test** on each whole link that matches its splice. The test links the image twice more, each time shifted by a different multiple of 32 bytes, with the names the image takes from other images left where they are. Every aligned 32-bit word must move by each shift, or keep its value under both.

The image's span runs from its first section's start to its last's end, in either of RAM's `0x0c` and `0x8c` views ([Images](#images)). A word that keeps a value in the span is a candidate **fixed address**. An address in another object that should move with the image needs a name, in the image's `symbols.txt` or, where a `gen/` range holds the address, in the `.syms` file that `tools/data.py` writes beside the range's C. The source that holds the address declares the name, `extern` in C or `.IMPORT` in assembly, so the linker writes the address.

For each other candidate, [`config/jp/kept.txt`](config/jp/kept.txt) says why it doesn't need a name. The game may fix the address regardless of the image's layout, as it does where a file loads over the image. Or the word may only look like an address: it might hold a glyph's bits or two instructions. The test fails if a candidate lacks a reason or a row doesn't hold a candidate. `build/relink/fixed.txt` lists each candidate, with what writes it and the reason. Whole-image `make relink` and `make shift` are currently verified for Japan (`REGION=jp`) alone.

## What writes each byte

The splicer builds each binary image from a buffer of zeros, never from a copy of the original. It writes only these, each checked against the original:

| Writer | Bytes |
|---|---|
| A source | Code, constants and data from the tree's C or assembly, where the source's rows place them. |
| A declared input | Data `tools/data.py` extracts from the disc: a `gen/` range, or a body, text or value a source imports. A range's `continues` declaration adds the padding before it ([Fill](#fill)). |
| Storage | The part of a source's bss that the file stores, as zeros. |
| Fill | The linker's fill, under the rules of [Fill](#fill). |

If a stored byte doesn't have a writer, the splice fails. It reports the image, the range, its section and whether the range is code or data, and doesn't leave an output image. The splice also fails if a byte has two writers, even where their values agree. Without the disc, `make check` and `make progress` still fail on code that the placements and fill leave unwritten.

Naming each byte's writer doesn't say how the original was written or built:

- Imported data is the disc's: the accounting counts it as `generated`, whatever the route of the source that imports it.
- Some sources named by address, `dat_<address>.c`, keep bytes whose declaration and owner are unknown, and their comments say so.
- `src/draw/action_link.c`'s alignment and `sdk/ninja/njCameraMotion.c`'s grafted object are accepted reconstructions, not records of how the original was built ([Patched R10](#patched-r10), [Grafted R10](#grafted-r10)).

## Regions

A region selects a retail release of the game via `make REGION=<name>` (defaulting to `jp`). [`config/regions.txt`](config/regions.txt) lists every supported release in disc-date order:

| `REGION` | Macro | Release | Product | Disc date | Parent |
|---|---|---|---|---|---|
| `jp` | `REGION_JAPAN` | Japan 1.007 | HDR-0001 | 1998-12-10 | — |
| `eu` | `REGION_EUROPE` | Europe 1.003 | MK-51000-50 | 1999-09-09 | `us` |
| `us` | `REGION_US` | US 1.005 | MK-51000 | 1999-10-05 | — |

Region-specific image tables, `compilers.mk` and `SHA256SUMS` go under `config/<region>/`, as does `jp`'s `kept.txt`. Body offset tables go under `offsets/<region>/` ([Stub and full builds](#stub-and-full-builds)). Files directly in `config/` (`regions.txt`, `asms.txt`, `parts.txt`, `declarations.txt`, `imports.txt`, `gcc.mk`, `dreamcast.mk`) are shared across regions. Per-region image layout constants (such as `1ST_READ.BIN` section extents, event aliases and disc directory) live in [`tools/images.py`](tools/images.py).

A region with a `PARENT` in `config/regions.txt` inherits any image directory, offset table or `compilers.mk` that it does not provide itself; its `SHA256SUMS` is always its own. Europe 1.003 supplies layout tables for 14 images and inherits the tables for 241 from `us`. It also inherits `compilers.mk` from `us`. Of its 255 primary disc files, 250 differ from the US files; all 255 have hashes in `config/eu/SHA256SUMS`.

The repository holds all regions' sources together. The build compiles the sources its region's `splits.txt` tables place. `make lint` uses clang-tidy and `tools/tags.py`; its checks also cover unplaced headers, but not sources placed only by other regions.

`build/` and `orig/` hold one region at a time. `build/region.txt` records the active region, and running `make` for a different region stops before writing anything. To switch releases in one checkout, run `make clean`. It removes `build/` but leaves `orig/` alone. Replace the old inputs in `orig/` with the new release's extracted files or its `.gdi` and tracks. Extraction copies only missing files, so replacing the `.gdi` and tracks alone won't replace old extracted files. A separate checkout also works. If an `orig/` file or extracted GDI file matches another region's `SHA256SUMS`, `tools/regions.py --whose` reports which `REGION` to use (or advises checking `1ST_READ.BIN` when multiple regions share the bytes).

Each compiler receives `REGION` set to the region's 0-based row in `config/regions.txt` and each region's macro set to its own row (`-define` for SHC, `-assigna` for asmsh, `-D` for GCC and clang). Where regions differ inside a shared file, guard the difference with one of these forms alone on its line:

| C | Assembly | Active for |
|---|---|---|
| `#if REGION <= MACRO` | `.AIF \&REGION LE \&MACRO` | `MACRO` and every region dated before it |
| `#if REGION > MACRO` | `.AIF \&REGION GT \&MACRO` | Every region dated after `MACRO` |
| `#if REGION == MACRO` | `.AIF \&REGION EQ \&MACRO` | `MACRO` alone |
| `#if REGION != MACRO` | `.AIF \&REGION NE \&MACRO` | Every other region |

An `#if REGION <=` (or `.AIF \&REGION LE`) conditional may continue with `#elif REGION <= MACRO` (or `.AELIF \&REGION LE \&MACRO`) for a later macro, and finish with `#else` / `.AELSE`. Because SHC passes `#pragma inline_asm` and `#pragma asm` text to asmsh unprocessed, place `REGION` conditionals around the inline body or block, never inside it.

The Python tools read each source through [`tools/regions.py`](tools/regions.py), which blanks inactive region lines and `REGION` directives while preserving line numbers. `make lint` runs [`tools/guards.py`](tools/guards.py) to enforce these directive forms and ensure no C file that tests `REGION` hides a conditional directive inside a comment or behind code. Run `python3 tools/regions.py --view REGION FILE` to see the source with its region guards applied. Because `build/shckit` does not evaluate asmsh conditionals, lint and the port feed it filtered `.src` views generated under `build/view/`.

An address cited in a comment belongs to the first region that compiles that line (checking parents before children, then earlier rows in `config/regions.txt`). `tools/tags.py` verifies `@asm` tag addresses in that region's build and skips them in later regions ([What lint checks](TAGS.md#what-lint-checks)).

## Accounting

Three views of the build answer different questions, and none stands in for another:

| Question | Run |
|---|---|
| Does each rebuilt file equal its original, every byte written as the rule above requires? | `make`, with the disc |
| What writes each byte, and how much of the code is C or assembly? | `make V=1 -W tools/splice.py` for each binary image's counts; `make progress` for the overall code totals and README.md's numbers |
| Which assembly is still open, and how many inline bodies, `#pragma asm` blocks and `.src` functions take each `@asm` kind? | `make review`, which doesn't verify the tags' claims ([Assembly evidence](TAGS.md#assembly-evidence)) |

Code SHC compiles from C counts as C even on the patched and grafted routes. An `@asm` tag's [basis](TAGS.md#assembly) is evidence, not proof.

### Units

- A count is of stored bytes, per image. Bss past an image's file isn't stored, so it doesn't count.
- A source placed in several images counts in each, so totals measure images, not distinct sources. A repeated event has no separate image or code count, though its disc file is checked.
- [`Config.code()`](tools/config.py) gives an image's stored **code regions**: fixed ranges in `1ST_READ.BIN` and `LOADER.BIN`, starting with the entry's 48 bytes in `DSGLH`, and elsewhere sections whose names start with `P`. The `PSG` sections and an event's C runtime are SDK code. In `1ST_READ.BIN` and `LOADER.BIN`, so are the entry, `P` up to `sbinit.c`, and the SDK members at the end of `P`. The rest is game code.
- The code regions hold instructions, literal pools, the switch tables that SHC writes, SHC's `00 09` padding, data that assembly keeps in code, the space that assembly reserves with `.RES`, and the linker's fill. README.md's **Code bytes** leave that fill out ([C and assembly](#c-and-assembly)).
- A change to what counts as code changes the denominator, and carries its own evidence ([What passing means](CONTRIBUTING.md#what-passing-means)).

### Categories

Each byte that an image stores falls in one category. The categories must add up to the image's size. Within its code regions they must add up to the size of those regions. The splicer fails if either total is off. `make V=1` lists the categories in this order:

| Category | Bytes |
|---|---|
| `c` | A source that SHC compiles straight to an object. |
| `shckit` | A source in `PATCHED_C`: `build/shckit` patches R10's assembly text. If the source has an `ALIGN`, `tools/align.py` sets the section alignment in the full build ([Patched R10](#patched-r10)). |
| `grafted` | The source in `GRAFTED_C`: R10's text with four of its donor's functions set in by `tools/graft.py`, then patched ([Grafted R10](#grafted-r10)). |
| `inline` | A source in `INLINE_C`, neither patched nor grafted: C with inline assembly, whose R10 text asmsh assembles unchanged. |
| `assembly` | `.src` files. |
| `generated` | Data from the disc that `tools/data.py` writes as C, with the padding that `continues` declares. Never code. |
| `fill` | The linker's fill between objects and sections, including the gaps that a `gen/` range's `end` or `start` bounds ([Fill](#fill)). |

Each source counts in its route's category, less any data that it imports, so `inline` holds a source's C and its inline assembly alike. Patched and grafted sources can hold inline assembly too.

### C and assembly

`make progress` writes README.md's numbers between its `<!-- progress -->` and `<!-- /progress -->` lines, or for another region than Japan between `<!-- progress REGION -->` and the `<!-- /progress -->` after it, and `make check` fails where they're stale. Each game-code row counts the game code in the images that `AREAS` in `tools/progress.py` assigns to it. The SDK libraries' row counts every image's SDK code. It doesn't give a binary count because the other rows count those images.

- **Code bytes** are a row's code regions less the linker's fill: the bytes that are C or assembly. The headline's 100% covers the whole code regions, fill included: source placements and justified fill must account for every byte.
- **C** is the categories `c`, `shckit`, `grafted` and `inline`, less the assembly that they hold. SHC's own lines around inline text are C: the alignment after each copy of an inline body and after each block, and the `RTS` and `NOP` after an inline body's own definition ([Inline text](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#inline-text-and-the-alignment-after-it)).
- **Assembly** is the `.src` files, and each inline body and `#pragma asm` block by its own bytes, at every copy that SHC writes. Space that assembly reserves with `.RES` counts as assembly bytes.
- C's share of the code bytes is rounded down to a tenth of a percent, and assembly's is the rest. The two make 100.0%, and C shows 100.0% only where there is no assembly.
- An assembly instruction or data byte has a basis where its `@asm` tag names one, and is open otherwise. A `.src` function's tag covers its bytes from the first label to the next function, so instructions and data before a file's first function are open. A `.RES` reserves space, not instructions or data, and doesn't take a basis. The basis share counts only assembly instructions and data, excluding that space. It rounds down to a tenth of a percent, with open as the remainder. A nonzero share below a tenth shows as `<0.1%`, and zero shows as `0%`.

For each `.src` file and `INLINE_C` source that the tables place, `tools/progress.py` takes each line's bytes from the listing beside its object:

- A pool word belongs to the lines that load it. The branch past a pool, its slot and its alignment belong to the line that asmsh puts the pool after.
- `tools/progress.py` fails if the listing lacks an inline body, or a block holding more than assembler comments. It also fails if C and assembly both load the same pool word, or if assembly with a basis and open assembly both load it.

## Releases

Japan 1.007's build runs three releases of Hitachi's SHC 5.0 under wibo, and [US 1.005](#us-1005)'s a release of 5.1 beside them. R32's asmsh, lnk and cnvs assemble, link and convert to S-records.

| Release | `shc.exe` PE timestamp | Builds |
|---|---|---|
| R32 | 1998-10-20 | Game code, events, the loader's own code, the C runtime and the `gen/` ranges. From the main executable's SDK 1.30J members: Kamui, the GD file system, and the GD and ADX decoders (`sdk/shinobi/gdDec.c` and `sdk/sofdec/adx_dcda.c`) |
| R10 | 1998-04-17 | Most other SDK members, among them Ninja, Shinobi, sound, Sofdec and 1.20J's `kmutil_workaround_for_sh_lnk_`; the movie's SDK members and the loader's own, under `loader/sdk/`; and every source with inline assembly |
| R26 | 1998-06-25 | Shinobi's overlay library, `sdk/shinobi/ov_main.c` |

A source's build route has a default SHC release. The regional `compilers.mk` sets `GAME_RELEASE` for game code and `gen/` ranges, `SDK_RELEASE` for SDK code, patched and grafted sources and sources with inline assembly, and `RUNTIME_RELEASE` for the C runtime and `GD_C`. A list such as `R26_C` selects R26 for the sources it names instead of their route's default. `V51R03` is SHC 5.1 Release 03; no Japanese route uses it by default.

C normally compiles straight to an object because SHC and asmsh pad code differently: for 32-byte alignment, SHC writes `00 09` and asmsh writes `09 00` ([Fill](#fill)). R10 writes assembly text only where the build needs it: for inline assembly, which R10 accepts only then; for a patched source; and for the grafted one.

The bytes don't always pick one compiler:

- **R32.** R31 wrote the same assembly as R32 for every R32-built C source in `src/`, `modules/`, `events/` and `loader/`, so the bytes don't choose between them. The build pins R32.
- **R10.** R10 compiles `sdk/shinobi/strt2.c` to the image's bytes; R26, R27, R28, R31 and R32 don't. R10's object orders its sections `P`, `C`, `D`. Its assembly text and SDK 1.20J's member use `P`, `D`, `C`. Linking erases the difference, so the image doesn't tell us which route produced it.
- **R26.** R26, R27 and R28 match `ov_main.c`. R31 and R32 agree with each other, not with the image.

Library banners date the SDK members on their own. The main executable has SDK 1.20J's `Shinobi Ver 1.25 Build:Nov 05 1998` and 1.30J's `gdFs Ver 1.05 Build:Dec 02 1998`; the loader has 1.20J's `gdFs Ver 1.02 Build:Oct 27 1998`.

### Patched R10

In Japan 1.007, a patched source compiles with R10 to assembly text. `build/shckit` applies the source's named patches, and asmsh assembles the result. A patch reads only the text, never the image. `PATCHED_C` in `config/jp/compilers.mk` names these sources, and `PATCHES` lists each one's patches. shckit's [patches.md](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md) describes what each patch does, which inputs it refuses and the evidence for it.

Each source's patches answer a concrete difference between R10's text and the image. Unqualified names are under `sdk/ninja/`.

- **`njControl.c`** gets [align-pool](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#align-pool). R10 writes every instruction, but its pool starts differently: at `0x8c6298c6` the image has a `NOP` and four zero bytes before the long at `0x8c6298cc`.
- **`njModel.c`, `njModelE.c` and `njModelS.c`** get [drop-inline-align](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#drop-inline-align), then align-pool. At `0x8c6299b2` and `0x8c62bbfa`, R10's `RTS` follows the inline body directly in the image, with no `NOP` to bring it to a 4-byte boundary.
- **The motion members**, `njMotion.c`, `njMotionE.c`, `njGetMotion.c`, `njMotLinkS.c`, `njMotLinkSrc.c`, `njMotSrc.c` and `njMotionS.c`, get [use-assembler-pools](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#use-assembler-pools), then [drop-r0-move-nop](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#drop-r0-move-nop). The image has R10's instructions with literals where asmsh lays them out, and no `NOP` after a `MOV Rm,R0` outside a delay slot.
- **`njMotionE.c`, `njMotLinkSrc.c` and `njMotSrc.c`** get drop-inline-align first. The image runs straight on to the `MOVA` at `0x8c615c3a`, the `FMOV.S @R12+,FR6` at `0x8c65424e` and the `ADD #8,R15` at `0x8c655f32`. Their inline bodies give their sizes, `size=n`: without one, R10 can put a pool ahead of the body, which use-assembler-pools refuses.
- **`njMotLinkSrc.c`** gets [fill-call-slot](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#fill-call-slot) last. R10 puts a `NOP` in the slot of each shape node step's `JSR` and the record pointer's `ADD` after it; the image has the `ADD` in the slot, at `0x8c6556b4` and `0x8c6556f2`. `njMotSrc.c` keeps its slot `NOP`s, at `0x8c656bba` and `0x8c656be4`.

`src/draw/action.c` and `src/draw/action_link.c` are game code and take `use-assembler-pools` alone. Although shckit documents that patch for Ninja's motion members and rules it out for SHC's own pools ([Where it applies](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#where-it-applies-and-where-it-must-not-2)), both files match the disc when asmsh lays out their literals anew (proving the bytes, not the original build method).

Unlike the motion members, both keep the `NOP` after `MOV Rm,R0` (`0x8c040f4e`, `0x8c041b7c`). Their sized inline bodies end on 4-byte boundaries, so the alignment before the `MOVA`s at `0x8c04126c` and `0x8c041fc0` adds no padding.

`src/draw/action_link.c` also has `ALIGN = P 32`, for the 28 zero bytes between `action.c`'s code and its own, which starts at `0x8c0419e0`. `tools/align.py` declares the section on 32 in the patched text, and the splicer writes the 28 bytes as the linker's fill. `config/jp/compilers.mk` gives the evidence beside the setting. Only a patched source's full build runs `tools/align.py`. An `ALIGN` on any other object fails the build, a patched source's stub object included.

### Grafted R10

The grafted route combines R10's assembly text of two C sources. `GRAFTED_C` names `sdk/ninja/njCameraMotion.c`, and `DONOR_C` its donor, `sdk/ninja/njCameraMotionOld.c`, SDK 1.00J's camera motion. The object at `0x8c6537e8` holds the source's fourteen functions. Four renamed donor functions follow, starting at `0x8c653df2`.

R10 writes assembly text for both sources. `tools/graft.py` inserts the donor's four functions after the source's own `njCameraMotion`, then the source's `PATCHES` apply, and asmsh assembles the result. [`tools/graft.py`](tools/graft.py)'s docstring explains how the script binds their symbols and pools and what it refuses. The object is checked like any other, and its bytes count as `grafted` in the accounting.

### US 1.005

US 1.005 adds a fourth compiler release, SHC 5.1 Release 03 (`V51R03`). [`config/us/compilers.mk`](config/us/compilers.mk) selects it for every default route and lists the few sources that still use SHC 5.0 releases:

| Release | `shc.exe` PE timestamp | Builds |
|---|---|---|
| 5.1 R03 | 1999-02-08 | Game code, events and `gen/` ranges; Sega's libraries under `sdk/` (Ninja, Kamui, Shinobi, sound driver, ADX, MW), the movie SDK, the C runtime and event runtime helpers; and `src/system/matrix_push.c` through assembly |
| R32 | 1998-10-20 | `sdk/ninja/kmglobal_kamui_lib.c` (identical to Japan 1.007) and `src/collision/polygon.c` through assembly |
| R10 | 1998-04-17 | `sdk/ninja/njCreateLight.c` and the patched and inline-assembly sources in `src/` except `src/collision/polygon.c` (R32) and `src/system/matrix_push.c` (5.1 R03) |
| R26 | 1998-06-25 | Shinobi's overlay library, `sdk/shinobi/ov_main.c` (identical to Japan 1.007) |

US 1.005 has no `LOADER.BIN`.

- `GAME_ASMCODE_C` routes game C with inline assembly (`src/collision/polygon.c`, which adds `polygon_fipr_distance2`) through assembly under game headers and flags (`R32` with `R32_GAME`).
- Under 5.1 R03, Ninja's motion members and `njCameraMotion.c` compile as plain C (no patches or graft). Only `njControl.c`, `njModel.c`, `njModelE.c`, `njModelS.c` (compiled by 5.1 R03) and `src/draw/action.c` / `src/draw/action_link.c` (compiled by R10) are patched.
- `src/draw/action.c` and `src/draw/action_link.c` set both `ALIGN = P 32` and `POOLS = yes`: `tools/align.py --pools` aligns their code sections and every `.POOL` emitted by `use-assembler-pools` to 32-byte boundaries (reproducing the bytes, not the original build method). Like `ALIGN`, `POOLS` is only valid on a patched source's full build.
- `njMem.c`, `njRotateEx.c`, `njScaleEx.c`, `njTranslateEx.c`, `njRotateViewYAbsolute.c`, `syCache.c` and `syIntCtrl.c` use inline assembly and take `SDK_INC` via `SDK_ASMCODE_C`.

### Europe 1.003

Europe 1.003 is dated four weeks before US 1.005, and the two releases share almost all their code. For the build, `config/regions.txt` names `us` as Europe's parent. Europe uses `config/us/compilers.mk` unchanged and overrides 14 of the 255 image directories. Eleven shared sources use `REGION_EUROPE` for regional differences, and `src/system/helpers.c` is European-only. Its disc stores overlay files under `SONICAD/` instead of `SONICADV/`, recorded by `DISC_DIR` in [`tools/images.py`](tools/images.py).

## Flags

For the Japanese matching build, [`config/jp/compilers.mk`](config/jp/compilers.mk) records SHC's `GAME`, `SDK` and `RUNTIME` flag sets and each source's overrides. They reproduce the bytes; a match doesn't identify the original options. `njTexLoad.c`'s `b=BSG32` also keeps its SDK member's section names. The build starts `BSG32` on a 4-byte boundary after `DSG`; the SDK member starts `BSG32` on a 32-byte boundary before `DSG`.

| Flag | Effect |
|---|---|
| `-code=machinecode` | Write an object. |
| `-code=asmcode` | Write assembly text, for asmsh. |
| `-cpu=sh4`, `-endian=little` | SH-4, little-endian. Every compile uses them. |
| `-define=DREAMCAST` | Define `DREAMCAST` to select the console side of a guard ([Switches](PORTS.md#switches)). Every compile uses it. |
| `-fpu=single` | `double` and `long double` behave as `float`. |
| `-double=float` | R10 treats `double` as `float` with this option, but keeps `long double` at 64 bits. R10 rejects `-fpu`. |
| `-speed`, `-size` | Optimize for speed, or for size. SHC warns when given both. |
| `-optimize=0` | No optimization. |
| `-noinline`, `-inline=10` | No automatic inlining, or inlining up to ten nodes. |
| `-noloop` | No loop unrolling. Without it, `mpvadec.c`'s `PSG` runs 576 bytes longer. |
| `-macsave=0` | Don't save and restore `MACL` and `MACH`. |
| `-aggressive=2` | Multiply by a floating constant's reciprocal in place of dividing by it. A quotient of constants folds as the division. |
| `-extra=a=800` | Under R26 and R32, align code, pools and the code after pools to 32 bytes. R10 ignores it. |
| `-extra=a=400` | The SH-4 workaround: insert `NOP`s and reorder adjacent instructions. `syMalloc.c` gets 14 `NOP`s with it, and five without. |
| `-extra=a=c00` | `a=400` and `a=800` together. |
| `-extra=a=440` | `a=400` with bit 0x40. Only `njMem.c` uses it, and `config/jp/compilers.mk` says why. |
| `-section=p=PSG,c=CSG,d=DSG,b=BSG` | Rename the code, constant, data and bss sections. `ov_main.c` uses `d=DSGLH`, and `njTexLoad.c` `b=BSG32`. |
| `-listfile=FILE`, `-show=object` | Write a listing with the object's bytes, from which a stub build's bodies are located. |
| `-sub=FILE` | Read the options from FILE. |

asmsh assembles each source's text with `ASMFLAGS`: `-cpu=sh4 -endian=little`, `-sjis` for Shift JIS text, and `-private`, without which it rejects `FSCA` and `FSRRA`.

### US and European flags

In [`config/us/compilers.mk`](config/us/compilers.mk) (shared by US 1.005 and Europe 1.003), `GAME` uses `-extra=a=1800` in place of Japan's `-extra=a=800`, and events take `GAME` whole (where Japan omitted `-extra`). Under 5.1 R03, `-extra=a=1800` adds bit `0x1000` while keeping 32-byte code/pool alignment; for example, `src/system/pad.c` builds four 16-bit constants inline instead of loading them from literal pools. `R32_GAME` retains Japan's flags for `kmglobal_kamui_lib.c`, `tactrl_kamui_lib.c` and `src/collision/polygon.c`.

| Library | Flags | Overrides |
|---|---|---|
| Ninja, Shinobi (except sound driver), ADX, MW | `-fpu=single -size -macsave=0` | `sj_mem.c` and `sj_rbf.c` add `-extra=a=400`; `kmutil_workaround_for_sh_lnk.c` takes Kamui's flags; `njCreateLight.c` keeps R10 and Japan's flags. |
| Kamui | `KAMUI` (`R32_GAME` + `-noloop`) | `tactrl_kamui_lib.c` (5.1 R03) and `kmglobal_kamui_lib.c` (R32) take `R32_GAME`. |
| Sound driver (`sd_*.c`) | Per-file flags + `-fpu=single` | `sd_pstm_open_port_mw.c` takes `-size -macsave=0`. |
| Movie SDK (`modules/movie/sdk/`) | Per-file flags under 5.1 R03 | Listed per file in `config/us/compilers.mk`. |
| C runtime and event runtime helpers | `RUNTIME` | Five double-precision members omit `-fpu=single`. |

Section assignments also shift in US/EU: `mpdrv.c`, `pdvib.c`, `pdvibmx.c`, `sybtcfg.c` and the `vms*.c` members link into `PSG`/`CSG`/`DSG`/`BSG` (Japan puts them in `P`/`C`/`D`/`B`), while `sg_syCbl.c`, `sg_syrtc.c`, `adx_fini.c` and `adx_fs.c` move the other way.

## Running SHC

SHC and R32's asmsh, lnk and cnvs are 32-bit Windows programs. The matching build runs them through `wibo-i686` (wibo 1.2.0) on x86 Linux ([Build](README.md#build)). `WIBO` names wibo itself; `R10`, `R26`, `R32` and `V51R03` name the release directories. Each must hold `shc.exe`, and R32 must also hold `asmsh.exe`, `lnk.exe` and `cnvs.exe`, all lowercase. Make checks for those last three files only when it downloads the release, not when you supply `R32`.

- Each compile sets `SHC_LIB`, `SHC_INC` and `SHC_TMP`, the last a directory of the object's own under `build/tmp/`: R10 names its temporary files from its process id's digits, so compiles that share a directory can clash.
- A command line past SHC's parameter buffer fails with error 3320, so the build passes SHC a `-sub=FILE` response file when compiling a stub to an object.
- SHC tracks five nested included files correctly. It can read a sixth but then resume at the wrong place in the first header that the source includes. Errors such as 2500 (E) and 2402 (E) then point after that header's `#include`, not at the sixth file.
- These tools report some warnings with status 0. The build treats a reported error or warning from a compile or an assembly as a failure. A source's `ADMITTED` permits the named warning once. Linking fails on any error or warning.

Paths have limits:

- Source paths must not contain hyphens: SHC rejects them with error 3305.
- Use one dot in a source file name: asmsh and cnvs reject extra dots in the file names that the build passes to them.
- R32 rejects an `SHC_LIB` of 111 characters or more, and R10 and R26 one of 116 or more, with error 3321. Keep the release directories' paths short.
- The build's paths are relative to the checkout, so the checkout's own path may hold spaces.

## C for SHC

The game's matching C is C89, as SHC 5.0 accepts it: no `//` comments, and no declaration after a statement. The vendored tools are C99, for the host's compiler.

**Order is layout.** Bss follows the first declaration of each name, `extern` declarations in headers among them. Initialized data follows definition order. Constants and a function's strings follow source order, and strings that an initializer names follow them all, in definition order. So moving a declaration or an include can move data.

`Sint32` is `long`. `int` has the same width but can compile otherwise: SHC compares a `long` with an `unsigned int` as signed, where C89 converts both to `unsigned long`. It compares an `int` with an `unsigned int` as unsigned, as C89 does.

Inline assembly, `#pragma inline_asm` and `#pragma asm`:

- R10 accepts it only when it writes assembly text, and writes lines of its own after each piece ([Inline text](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/patches.md#inline-text-and-the-alignment-after-it)).
- `#pragma inline_asm(f(size=n))` gives an inline body's size in bytes, by which R10 places pools. A larger size can move a pool ahead of the expansion.
- A nonempty `#pragma asm` block, even one holding only an assembler comment, flushes the pending pool behind a branch. SHC doesn't emit anything for an empty block.
- SHC writes a block before the following function's section line. A block before a section's first function therefore names the section itself.
- An inline body stands under `#ifdef DREAMCAST`, with formatting off. clang-tidy doesn't define `DREAMCAST`, so it skips the body ([Switches](PORTS.md#switches)). A block outside a function stands the same way and ends in an empty assembler comment. The comment's `;` ends the text that clang-format reads as C.
- An SHC extension in C stands the same way, with its ISO C spelling under `#else` for clang-tidy. `loader/sdk/kmsurfac_workaround_for_sh_lnk.c` sets a pointer through a cast used as an lvalue, which R10 accepts with warning 1022; its `ADMITTED` permits that warning once.

R10 builds inline assembly in `sdk/`, `src/` and `modules/movie/sdk/`. Anywhere else, a source with inline assembly needs a rule of its own, its release and flags shown by a byte match. Without one, make stops rather than guess.

## Assembly sources

R32's asmsh assembles each `.src` file under `ASMFLAGS`. A single-precision constant uses an `S` exponent, as in `.FDATA.S F'3.4S+38`; an `E` exponent draws warning 826, `ILLEGAL PRECISION`. `make lint` holds every `.src` file to shckit's [check](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/check.md) and [lint](https://github.com/reshaped/shckit/blob/b8e4d6841edfd8b5afca3170c3d6d9f786c6270f/docs/lint.md).

An exported label's comment should give its C declaration, where it has one, and what it does or holds. A function's one `@asm` tag ends the comment above one of its labels ([Where the tag goes](TAGS.md#where-the-tag-goes)), as in the comment for `__SetSP` in `src/system/crt0.src`:

```text
; void _SetSP(void *sp)
; set the stack pointer to sp
; @asm abi: stack-written, MOV R4,R15 at 0x8c010388 sets the stack pointer
__SetSP:
```

For exported labels, `shckit lint` requires a comment but doesn't check its contents.

## Images

Each binary loads at one of these addresses:

| Load address | Binaries |
|---|---|
| `0x8c010000` | `1ST_READ.BIN`, the main executable |
| `0x0c900000` | a stage, a boss, a field or a minigame; `AL_MAIN`, the code that the gardens and the Chao race share; the menus or `SUMMARY` |
| `0x0c920000` | the Egg Carrier, outside or inside, beside `ADV01OBJ` |
| `0x0cb00000` | Tikal, beside Perfect Chaos or the Past |
| `0x0cb80000` | a Chao garden or the Chao race, beside `AL_MAIN`; or an event |
| `0x8ce00000` | `LOADER.BIN`, the hand-off to Dream Passport |
| `0x8ceb0000` | `MOVIE.BIN`, the movie player |

The Dreamcast's RAM appears at both `0x0c000000` and `0x8c000000`, and the game uses both. `ADVERTISE.PRS` (the menus) and `SUMMARY.PRS` link at `0x8c900000`, not where they load: the two addresses reach the same RAM.

- `1ST_READ.BIN`, `LOADER.BIN` and `MOVIE.BIN` are stored as they load. Every other binary is a `.PRS`, and its image is the file decompressed.
- Each image has a lowercase directory in `config/<region>/`. The `splits.txt` there opens with the file's name: `# STG01.PRS, Emerald Coast`. The default disc path is `SONICADV/NAME.PRS`. `FILES` in `tools/images.py` names the exceptions: `1ST_READ.BIN`, `LOADER.BIN` and `SONICADV/MOVIE.BIN`.
- An image links where its first section starts. [`tools/images.py`](tools/images.py) records each region's `1ST_READ.BIN` bounds (for Japan, linking at `0x8c010000`, ending its file at `0x8c688100` and running bss to `0x8c8fd160`).
- Repeated events that match another event byte for byte are recorded in `EVENT_ALIASES` in [`tools/images.py`](tools/images.py) (four in Japan; two in US and Europe, where `EV0054` and `EV0111` are distinct images). Each alias is checked as an original but has no image directory of its own.

Most of the loader's SDK members are the main executable's sources, linked again at the loader's addresses. The rest are its own SDK 1.20J members under `loader/sdk/`, where R10 compiles the C. Eight of them include a source that R32 builds for the main executable, to compile the same C with R10 and different flags: `loader/sdk/gdDec.c` includes `sdk/shinobi/gdDec.c`, and seven `*_workaround_for_sh_lnk.c` members include their `sdk/ninja/*_kamui_lib.c` counterparts.

After decompression, an event file opens with the head from the event's `head.c`. The head is in `DHEAD` and holds pointers to the entry and the texture list that `src/event/play.c` reads. The file ends with `D`. `P` ends on an 8-byte boundary, as does `C` when present. `B`, when present, starts at the file's end rounded up to an 8-byte boundary.

### Stage loading

`loader_read_stage_files` in `src/system/loader.c` picks binaries by the stage numbers that `src/stage/stage.h` defines. The table below omits `SONICADV/` and the `.PRS` suffix from the filenames. `stages()` in `tools/stages.py` reads `loader_read_stage_files`' switch, for `make dc`'s content and import check ([Content](PORTS.md#content), [Imports and the census](PORTS.md#imports-and-the-census)).

| Stage numbers | Binaries |
|---|---|
| 0-10, 12 | `STG00`-`STG10`, `STG12` |
| 15-18 | `B_CHAOS0`, `B_CHAOS2`, `B_CHAOS4`, `B_CHAOS6` |
| 19 | `B_CHAOS7` and `TIKAL_PROG` |
| 20-22 | `B_EGM1`, `B_EGM2`, `B_EGM3` |
| 23 | `B_ROBO` |
| 24-25 | `B_E101`, `B_E101_R` |
| 26-28 | `ADV00` |
| 29 | `ADV01OBJ` and `ADV0100` |
| 32 | `ADV01OBJ` and `ADV0130` |
| 33 | `ADV02` |
| 34 | `ADV03` and `TIKAL_PROG` |
| 35 | `MINICART` |
| 36-37 | `SHOOTING` |
| 38 | `SBOARD` |
| 39-41 | `AL_MAIN` and the corresponding `AL_GARDEN00`-`AL_GARDEN02` |
| 42 | `AL_MAIN` and `AL_RACE` |

`src/main.c` loads `LOADER`, `ADVERTISE` and `SUMMARY`; `src/progress/movie.c` loads `MOVIE`; and `src/event/play.c` loads each event by its number in four hex digits, as `EV0001.PRS`.

### Motion files

Seven files on the disc hold the characters' motions and the actions that play them. Most of the actions use models from `1ST_READ.BIN` as their objects: the actions in `S_MOT.PRS`, for example, use `sonic_object`. The motion files don't contain code, so they aren't binaries, but each is an image. Each has a directory under `config/<region>/` with a `splits.txt` that gives it one section, `D`, and one `gen/` range, both covering the decompressed file at its load address.

| File | Loads at |
|---|---|
| `S_MOT.PRS`, `K_MOT.PRS`, `A_MOT.PRS`, `E_MOT.PRS`, `B_MOT.PRS` | `MOTION_AREA` |
| `S_SBMOT.PRS` | `SONIC_BOARD_AREA` |
| `M_SBMOT.PRS` | `TAILS_BOARD_AREA` |

`set_character` calls `loader_read_character_motions` to read the character's file, and the file stays in `MOTION_AREA` as the stages play. A motion file's `symbols.txt` names each definition that another image takes from it. `1ST_READ.BIN`'s sources name actions, models and texlists from these files. `config/jp/1st_read/imports.txt` lists them, and headers such as `src/player/s_mot.h` declare them. The motion files' tables also name two motions that `B_CHAOS7`'s data plays. In `tools/images.py`, `motions()` selects images that don't have a code section, and `binaries()` gives every other image.

The matching build reads each motion file as an original: `config/jp/SHA256SUMS` lists it, and make's extraction from a `.gdi` writes and checks it with the rest. A source's own link binds each name that `1ST_READ.BIN` takes from a motion file at the address in the motion file's `symbols.txt`. That's the definition's linked address in the original image. `make dc` links each motion file from its [content](PORTS.md#content).

## Image tables

An image's `splits.txt` places its sources' sections, and its `symbols.txt` names addresses. The Python tools that read these tables use `tools/config.py` and `tools/tables.py`, which reject a malformed row and give its file and line. A `splits.txt` row has one of three forms:

```text
SECTION START END
SOURCE SECTION START END [BOUNDARY...]
fill BYTE
```

From `EV0001`'s `splits.txt`:

```text
fill                    0xff
P                       0x0cb80008  0x0cb83018
events/shared/fade.c    P           0x0cb82880  0x0cb82a0c
```

- A range is `[START, END)`, in linked addresses. An address is `0x` and eight lowercase hex digits, and a fill byte `0x` and two. `#` starts a comment.
- A source's first placement in a section starts its object's section. Later placements in that section can't start below the first. The highest placement ends where the object's section does. Linking fails on a placed section that the object lacks, on an unplaced section that holds bytes, and on a byte written outside the source's ranges.
- A `BOUNDARY` applies only to a `gen/` range: `end`, `start N` or `continues N`. `N` is a power-of-two alignment in decimal. Each form may appear at most once on a row, and `start` and `continues` can't appear together ([Fill](#fill)).

```text
gen/stg08/d_0cac2838.c  C  0x0cac2838  0x0cac2f5f  continues 4  end
```

In images with section rows, the rows and justified fill cover the stored image. A section has at most one row; the rows run from the first one's start to the file's end, with only bss past it. Gaps between rows must be justified by [Fill](#fill). The build fails if the rows and justified fill leave a stored byte uncovered, or if a row doesn't span the extent that `tools/images.py` gives its section ([Section-boundary tables](#section-boundary-tables)).

`1ST_READ.BIN` has no section rows: its sections, and the code ranges of it and `LOADER.BIN`, are fixed in `tools/images.py`. In every other image, a section's name decides whether its bytes are code ([Units](#units)).

A `symbols.txt` row is `ADDRESS NAME`, the name as in C, without the object format's leading underscore. Each name has one row; several names may share an address. `make relink` fails if the whole link defines a name at an address different from the one in its row. It reads only the names that objects export, so a static's row goes unchecked. An image's table may name addresses in a binary loaded beside it. A garden's table, for example, names addresses in `AL_MAIN`. Every image but the loader (`ALONE` in `tools/images.py`) also takes `1ST_READ.BIN`'s names outside its own span, in linked addresses, where its own table doesn't give them.

The US and European discs carry identical copies of `EV00C4.PRS`. Its imports point to a different resident layout from either disc's. The overlay's [disc.txt](config/us/ev00c4/disc.txt) records each such `ADDRESS NAME` pair. Only a name inherited from `1ST_READ.BIN` can have a row. Extraction reads the action's object pointer at that address and the matching link reproduces it. The GCC link takes the object by name from the region's own resident image, as it does for the event's calls.

An image with `gen/` ranges has a `data.txt` too, which gives each definition in those ranges ([Generated ranges](#generated-ranges)).

`1ST_READ.BIN` takes definitions from images loaded beside it through `config/jp/1st_read/imports.txt`. A row is `NAME IMAGE [SYMBOL] [hand-off: REASON]`: the name that main uses, the image defining it, and that image's own symbol if the names differ. The link takes the address from the image's `symbols.txt`; the imports table doesn't repeat it.

The two rows for `LOADER.BIN` end in `hand-off:` and a reason. Main loads the file and then hands control to it, so the two don't run together ([Coordinated link](PORTS.md#coordinated-link)). Images sharing RAM can each define the same name: `B_ROBO` and `B_E101_R` each link `e101_r_land`. Main takes `B_E101_R`'s definition as `e101_r_land`, and `B_ROBO`'s as `eggmanrobo_land`.

For `1ST_READ.BIN`, `make dc` reads five more files: `uses.txt`, `census.txt`, `kernel.txt`, `heat.txt` and `order.txt`. `STG01` and `EV0034` have a `kernel.txt` too ([Imports and the census](PORTS.md#imports-and-the-census), [Coordinated link](PORTS.md#coordinated-link)).

### Sections and fill bytes

- An image doesn't store section names. The tables use SHC's `P`, `C`, `D` and `B`, and the names that `-section`, `#pragma section` and `.SECTION` give, such as `PSG`, `PHEAD`, `CHEAD`, `DHEAD`, `DSGLE` and `ADVERTISE`'s `DEND`.
- The fill byte is `0x00`, and an event's `fill` row gives `0xff`. It fills what linking leaves unwritten: the linker's gaps, and the space that an object reserves.
- Bss, `B`, `B32`, `BSG` and `BSG32`, holds zeros whatever the fill byte.
- An image's bss may run past its file; `1ST_READ.BIN`'s isn't stored at all. The splicer checks the part that the file stores, and requires a linked source's bss past the file to be zero. A `B` row past the file ends with the last source's bss, unless its table records evidence for another end.

### Section-boundary tables

SHC does not compute linked section bounds, so binaries that store those bounds use assembly tables, with `STARTOF` and `SIZEOF`:

| Table | Image | What it holds |
|---|---|---|
| `sdk/shinobi/strt1.src`, at the starts of `C` and `CSG` | `1ST_READ.BIN`, `LOADER.BIN` | Sections' bounds |
| `modules/movie/sdk/mpvasec.src` | `MOVIE.BIN` | The bounds of `PSGSFD00` to `PSGSFD03` |
| `bounds.src` at the end of `C` | `B_ROBO`, `B_E101_R` | The starts of `D`, `R` and `B`, and the ends of `R` and `B` |
| `bounds.src` as `DEND` | `ADVERTISE` | `B`'s start and `DEND`'s own end |

`tools/images.py` records these extents, and section rows must cover every nonempty extent (except in `1ST_READ.BIN`). A section row starts at its extent's start, spans the extent, and may run on to the next section's start; placements inside a bounded section must fall within its extent.

Where `D` precedes `D32` (or `DSG` precedes `DSG32`), the first extent ends where the second starts, and a nonempty second section either gets its own row or falls under the first section's row. [`tools/link.py`](tools/link.py)'s docstring explains how linking starts and reserves these sections so `STARTOF` and `SIZEOF` match the originals.

## Objects

A source is one complete object, and its rows place every section of it that holds bytes. The boundary between objects matters even where two arrangements make the same instructions: padding, constants, inlining and strings can show a boundary that the code alone doesn't reveal. Where fill and alignment don't show it, the comment beside the row records the evidence ([Seams in the tables](#seams-in-the-tables)).

### Alignment

- With `-extra=a=800`, R26's and R32's code sections, pools and the code after pools align to 32. Even a final pool with no code after it rounds the object's code section up to 32, so two functions can meet right after a pool, across an object boundary or not.
- Without it, as in events, or under R10, code sections align to 4, and a pool aligns only its long words to 4, so a pool, and the code after it, can start off 4.
- R10's machine-code objects start every section on 4. R32 starts constants, data and bss on 8, but aligns the items in them to at most 4. So a 4-byte gap before an item on 8 can mark an object boundary, and where R32 builds every object in such a section, two items meeting off 8 belong to one object.
- An assembled object's sections align as its text's `.SECTION` lines say. A patched source's `ALIGN` can raise a section's alignment, and its `POOLS` that of the section's pools ([Patched R10](#patched-r10), [US 1.005](#us-1005)).

### Fill

An object's section ends at its start plus its declared size, which includes reserved space. The linker starts the next object at that end rounded up to the next object's alignment, and the gap holds the image's fill byte, or zero in bss.

A section starts on its first object's alignment. The splicer's candidates for it, `gen/` ranges aside:

| Evidence | Alignment |
|---|---|
| A row places an object at the section's start | That object's |
| No row does | Each placed object's, standing in for the first |
| None is placed, in `1ST_READ.BIN`'s `D32` or `CSG32` | That of `FIRST_EMPTY` in `tools/images.py`: `strt1.src`, which declares the empty `D32` and `CSG32` on 32 |
| None is placed, elsewhere | Both 4 and 8, on which R10 and R32 start data; none for a code section |

Where alignment justifies the fill before a section, every candidate must give the same start. Using a later object in place of the first assumes that both alignments give the same start. That can fail: `1ST_READ.BIN`'s `C` starts on 4, at `0x8c1283cc`, with strt1's constants, though the R32 objects after them are on 8. A row places `strt1.src` there, so its alignment decides. In `STG12`, the last `P` placement ends six bytes before a `gen/` range starts `D`, and the objects placed in `D` give the alignment, 8.

The splicer writes a gap as the linker's fill only where the tables show it:

- **Between two sources in a section,** where the second starts exactly where its object's alignment puts it after the first's last row, and no object's section spans the gap.
- **From a section's last placement to the next section,** where that placement is a source's and every candidate alignment for the next section rounds its end to the next section's start. The gap may lie partly inside the section's row and partly between rows. Inside the section's row, no fill follows a `gen/` range that is its last placement.
- **Between section rows,** where every candidate alignment gives the later start, or an extent does ([Section-boundary tables](#section-boundary-tables)). The loader's `D` starts at `0x8ce06cc0`, 24 bytes after `C`, where strt1's table puts it, though its first object declares 4.
- **At `1ST_READ.BIN`'s fixed boundaries:** from the last placements in `P` and `PSG` to `C` and `CSG`, and from those in `D`, `CSG` and `DSG` to the starts of `D32`, `CSG32` and `DSG32`.

A gap of stored bytes not justified by these rules must be emitted by a source or declared by a `gen/` range's row; otherwise the build fails.

A `gen/` range's bytes don't show an object's size or alignment. For a gap after the range or before it, within a section, the row must declare the boundary, with the evidence in the comment beside it:

| Declaration | Meaning | The gap that it allows |
|---|---|---|
| `end` | The range ends at its object's section end. | Fill from the range to the next object's aligned start, or to a range that declares `start N`. |
| `start N` | The range starts an object aligned to `N`. | Fill before it, from a source's last row or a range that declares `end`. |
| `continues N` | The range continues the preceding source's object, whose strings are padded to `N`. | Padding inside that object, not linker fill. |

Each gap must match the rounding exactly and hold the fill byte, and an unused declaration fails. `start N` also needs `N` among the section's candidates in the table above: an object placed in the section on `N`, standing in for the range's, or, with none placed, 4 or 8. `continues N` can't exceed 4: SHC doesn't align any single constant, datum or bss item past 4. **Alignment validates a declared boundary; it does not establish one.**

When `-extra=a=800` aligns code to 32, SHC pads inside an object with `00 09`, a byte-swapped `NOP`; asmsh uses `09 00`, the true `NOP`. Assembled code therefore shows fewer object boundaries. Elsewhere, as in events, SHC reserves the padding space instead, leaving the image's fill byte ([Sections and fill bytes](#sections-and-fill-bytes)). The splicer rejects a game-code boundary beside SHC's `00 09` padding. Outside events, which lack `-extra=a=800`, it also rejects a game-code start off 32 or an end off 32 with no fill after it. It doesn't apply these checks to SDK code or to the ends of a game-code region ([Units](#units)). In 20 images, `PHEAD`'s end is one such end.

### Literal pools

SHC can defer a function's literals to a pool after later functions, so combining sources can move a pool and the code after it. A section change ends the code before it with any pending pool. A literal load reads its own object's pool, and a call to another object loads a pool word rather than using `BSR`, so a literal load or a `BSR` across a function boundary shows both functions are in one object.

### Inlining

Under `-speed` or `-inline`, SHC may expand a small function defined anywhere in the same file. `-noinline` stops automatic expansion, and `-optimize=0` stops expansion from `-speed`. `#pragma inline` expands the functions that it names even under `-size`, `-noinline` or `-optimize=0`. Neither expands a call in an operand that `&&`, `||` or `?:` may skip. SHC omits a `static` function from the object if every call is expanded and the function's address is never taken. So combining files can bring an expansion across a proposed boundary.

### Strings

SHC merges identical string literals within one file, and separate objects keep separate copies. So combining sources can move strings without changing them.

### Seams in the tables

A **seam** is a boundary between two objects that fill and alignment don't decide. The comment beside the row records the evidence, mostly from two experiments:

- **As one file:** Concatenate the sources (keeping any generated data between them and reconciling declarations), compile with the first source's flags, and link each section at the lower start.
  - Report `"N of M code bytes differ"` (in bytes, unlike `@hack`'s 2-byte words). `M` is the original byte span from the lower start to the last byte the two separate links write (including 32-byte alignment padding only when the second object's code follows it); `N` is the differing bytes within that span.
  - If the combined code changes length, state by how much (`N` counts across all shorter bytes, or the first `M` bytes if longer). If only pool words differ, name the data that moved. `"One file or two build the same"` leaves the seam open.
- **Split there:** cut an `-extra=a=800` source at an unpadded function on 32, keeping declarations and data in both files and declaring the calls between them. "The code builds the same" compares functions, not data, and alone doesn't justify a split: keep the source whole and record what else there is.

Other images help. A shared source is one object everywhere, so a seam that one image shows constrains the others. Event objects often meet without fill, since their code aligns to 4, but other neighbours or a known SDK member's extent can show the seam. `events/shared/move.c` and `mover.c` always appear together, so no layout decides theirs. A boundary on 8 in constants, data or bss can move between items without changing a byte. Record what each experiment distinguishes, not just whether it matched.

## Declared data

A source imports disc data through a typed declaration. An initializer that it imports whole, a **body**, is a generated `.inc` file included alone between `= {` and `};`. The include path drops the source's first directory and `.c`, then adds the datum's name: `src/system/util.c` includes `system/util/font_wide.inc` for `font_wide`. A source including a body, `text.inc` or `values.inc` is a **body source** ([Text](#text), [Values](#values)). Here a body is data, not an inline assembly body.

```c
static const Uint32 font_wide[WIDE_GLYPHS * GLYPH_WORDS] = {
#include "system/util/font_wide.inc"
};
```

Keep array extents in the declaration: with `[]`, the stub's zero body would make the array one element long. A `static` variable inside a function imports a body the same way. An automatic array needs constant extents; SHC initializes it from a template in the constants, which the stub listing locates by its size and the function that loads it.

### Stub and full builds

`BODY_C` in the [Makefile](Makefile) finds body sources by lines ending `include "PATH.inc"`. The stub rules cover game code, the game's route through assembly, the SDK's, `GD_C`'s and patched routes, but reject body sources on R26, runtime, grafted and `ASMCODE`'s inline-assembly routes. They also reject the loader's own code and patched sources in `src/`, whose stub header paths differ from their full routes. Supported sources compile twice, both times under the same route:

- The stub build compiles with zero bodies, zero values and placeholder texts from `build/stub/`, so it doesn't require the disc. The listing used to locate each body comes from SHC, or from asmsh for a patched source. asmsh's listing gives no strings as SHC's does, so a patched source can't take texts.
- The full build compiles with the bodies, texts and values that `tools/data.py --bodies` extracts from the original using the source's table of offsets. The generated `.inc` files and `bodies.txt`, which gives each item's address, size and type, go under `build/gen/<source path less .c>/`.

Where code depends on a text's contents, as `_builtin_strcpy` of a literal does (SHC copies it byte for byte, up to its null), the source defines `TEXT_FILLED`: each stub text is then its number repeated over its whole length, so the stub's code is the full build's, as in `modules/movie/sdk/mpv_lib.c`. Such a source takes 255 texts at most.

A body source's table, `offsets/<region>/<source path less .c>.txt`, records where its data lies in the original. For each named datum, body-backed automatic array and text, a row gives its section, offset within the source's part of that section, and size. `tools/data.py --offsets` derives the table from the stub listing; [`tools/offsets.py`](tools/offsets.py) defines its rows. Renaming, resizing or removing an item invalidates its row, and a new item needs a row. `tools/data.py --bodies` rejects any body, automatic array, text or value that the table fails to place, and any size that differs from one that it reads in the source's declaration.

The matching build checks these tables on x86 Linux, where it runs SHC. `make check` rebuilds each under `build/offsets/` from its stub listing and compares it byte for byte with the tracked table, rejecting stale or orphaned tables. `make`, `make relink` and `make shift` check them before extracting data. `make offsets` updates changed tables and removes orphaned ones. If a source is renamed, use `git mv` for its table.

`make dc` and `make dc-disc` read the tracked tables without running SHC or reading listings. If a table is missing or stale, make stops and points to `make offsets` on x86 Linux. On macOS, restore a missing tracked table from Git; change a renamed datum's row by hand, and take other changes from `make offsets` on Linux. `make check` verifies hand-edited rows just like generated ones. `make dc-check` checks that each body source has a readable table. It doesn't run a stub build, so it can't verify the offsets against a stub listing.

The splicer allows the two builds' linked sources to differ only inside the bodies, texts and values listed in `bodies.txt`. It rejects a listed item that lies in code. If several images place the same source, its bodies come from its **home**, the first of those images by name. Every image is checked against its own original. Lint reads the stub bodies, so keep `/* NOLINT(misc-include-cleaner) */` on the include for a header that only the full bodies need.

### Types and pointers

A body may use Ninja's types, integers, `Float`, `char` and the types that the source or its headers declare. `tools/data.py` lays them out as SHC does, following structs, unions, enums, typedefs and object-like macros, and rejects bit-fields, `double` and a name defined two ways.

- Struct padding must be zero in the original. A union is initialized through its first member. A multidimensional array of records keeps its inner braces, one of scalars is written flat, and a pointer into either keeps its subscripts.
- A pointer keeps its declared type. A cast drops `const` or `volatile` only where the destination needs it, as for `lap_label_frame` in `modules/minicart/lap.c`.
- A pointer into an `extern` array can name an element if the declared extent includes that element and there isn't another named address between it and the start of the array. A pointer to a union's first array member can name that member, as `dome_uvs.uv` does.
- A nonzero value outside memory, such as an offset that a loader relocates, stays a cast number; a pointer to an array can't hold one.

A body may point only to the source's own data, a function declared in the source or its headers (at its start), or a symbol in the image's tables:

- A pointer to a table symbol's data needs an `extern` declaration with a one-word or `struct` type.
- A pointer to the source's own data requires the target to be the first declarator on its line (a one-word or `struct` type, or one of the file's unions or untagged structs).
- A function referenced only by a body must not be `static`, because the zero-body stub would omit it and shift later code.
- Because the stub would also omit string literals referenced only by a body:
  - tables of strings and pointers stay C using `TEXT_n` ([Text](#text));
  - tables mixing strings and numbers stay C using `VALUE_n` ([Values](#values));
  - a standalone string referenced by a body becomes a named `char` array with its own body (only where 1-byte array alignment and 4-byte literal alignment place the bytes identically, as in `modules/b_e101/land.c`).

### Text

A source's string literals from the disc are `TEXT_n`, numbered from 1. The source must define each `TEXT_n_LENGTH` and include its generated `text.inc`. The length excludes the terminating null. The include path drops the source's first directory and `.c`: `src/progress/playable.c` includes `progress/playable/text.inc`.

A stub text keeps its declared length, with contents of its own so SHC can't merge two: its number, then zeros. Past 255, the generator picks a leading byte that no other text of that length uses.

### Values

A record that mixes strings and numbers keeps its initializer in C. Its pointers name symbols, point to strings or are `NULL`; its imported strings are `TEXT_n`, and its imported numbers are `VALUE_n`, numbered from 1. Each `VALUE_n` stands for one arithmetic member or element, as in `modules/stg01/kinds.c`:

```c
{VALUE_1, VALUE_2, VALUE_3, VALUE_4, NULL, ring_step, TEXT_1},
```

- A value appears once, directly in the initializer of a datum that the stub listing locates: never in a macro, in code or for a pointer.
- Every aggregate has braces of its own, except a `char` array initialized by a string, so the type alone decides which member each value stands for.
- The source includes `values.inc` by the same path rule: `modules/stg01/kinds.c` includes `stg01/kinds/values.inc`.
- An imported table of numbers and symbols without strings uses a body instead.

The stub defines each value as 0. `data.py --bodies` lays out the datum as it does a body, finds each value's member, and records it in `bodies.txt` with that member's size. Both builds name the same texts, so they differ only in the bodies, the values and the texts' contents.

## Generated ranges

`tools/data.py` writes the disc's data as C, each definition as the image's `data.txt` gives it: Ninja's models, motions and texture lists among them. Ninja here is Sega's 3D library, not the build system.

- A `gen/<image>/d_<address>.c` placement imports a data range of the original image that starts at `<address>`, on an 8-byte boundary. `tools/config.py` rejects a placement in code or at an address other than the one in its name. `tools/data.py` rejects a starting address that isn't 8-byte aligned.
- Its row lies in `D`; in `DHEAD`, with `#pragma section HEAD`; or in `C`, with `const` data. The `C` case includes strings that the generated data names but that no source holds, such as a land's texture names. Any other section fails.
- `build/gen/` holds the ranges' C under `build/gen/<image>/`, the bodies under `build/gen/<source path less .c>/`, and each decompressed `.PRS` original under `build/gen/img/`.
- A range's bytes come from the disc, so only the splice and `make dc` check them against the disc: the splice for a binary, and `make dc` as it links the image's [content](PORTS.md#content).
- In the matching build, a `pointers` or `mixed` word of `1ST_READ.BIN`'s data that points outside its image stays a number, unless it holds an import's address ([Image tables](#image-tables)). Then it names the first import that `imports.txt` gives there, since the link binds that name by its address alone.

`config/<region>/<image>/data.txt` gives each definition of the image's `gen/` ranges, in address order, one row each: `ADDRESS DEFINITION`. From `ADV00`'s:

```text
0x0c913de0  land_entry[269]
0x0c9163b4  land
0x0c916e30  material[1]
0x0c916e44  strips[31]
```

- A definition is a kind, or a C type that the image's declarations lay out, with `[COUNT]` for an array. The kinds are [`tools/items.py`](tools/items.py)'s: Ninja's structures and a land's or path's; `mdataN`, an mdata of `N` factors; `string`; and the bytes that no structure claims, as `pointers`, `mixed` words, `floats`, `words`, `halves` or `bytes`. A `string`'s count is its bytes: its text, its null and any zeros after it.
- The matching build writes the binaries' rows as C, and `make dc` writes every image's rows as its content ([Content](PORTS.md#content)). Both include `ninja.h`, `collision/world.h` for a land, and `path/path.h` for a path. For a row that gives a struct or union, both include the header that defines the type unless that header lies under `sdk/include`.
- `vouched` after `pointers`, `mixed` or a C type marks words in RAM's `0x0c`/`0x8c` views as addresses (disallowed after any other kind; used only by `make dc` and `make pc`).
  - Content emits `pointers`/`mixed` words in those views as pointers and 32-bit C integers as cast addresses (`Sint32`/`Uint32`); without `vouched`, such words fail because raw bits don't distinguish addresses from integers.
  - Outside `0x0c`/`0x8c`, `pointers` and `mixed` fail while integers stay numeric. `tools/census.py --disc` rejects `vouched` in motion files if any word holds an address inside `1ST_READ.BIN`.
- A `#` line above a row says why its definition is what it is, where the bytes alone don't show it.

No tool proposes a row, and no build infers one: a build writes only the definitions that the rows give, from the disc's bytes. Choose a row's definition from the bytes and the code that reads them. Matching bytes don't say what the data means, so the code is the evidence for the row. Edit `data.txt` to give data a better type or add rows for data that a source gives up. When changing a row or the generator, compare the generated C as well as the hashes, since equal bytes can hide a poorer declaration. Leave SHC's objects out of that comparison: they contain a build timestamp.

## Hashes

Two files of hashes have different jobs.

**`tools/SHA256SUMS`** pins downloads: wibo, the SHC archives, clang-format and clang-tidy wheels, the SH-4 toolchain's GNU tarballs and SH4ZAM files ([Toolchain](PORTS.md#toolchain), [SH4ZAM and the runtime](PORTS.md#sh4zam-and-the-runtime)), the engine's llvm-mingw and pl_mpeg ([`engine/mk/native.mk`](engine/mk/native.mk)), Vulkan headers and glslang ([`engine/mk/replay.mk`](engine/mk/replay.mk)), and the vendored tools. The vendored gdi, prskit and shckit are maintained in their own repositories; each has a `# REPOSITORY COMMIT` line followed by a hash for every file copied into `tools/TOOL/`. To refresh one:

```sh
python3 tools/vendor.py TOOL COMMIT
```

[`tools/vendor.py`](tools/vendor.py)'s docstring describes the refresh and its `--check`, which `make test` runs.

**`config/<region>/SHA256SUMS`** records what that region's build must match, one `HASH  PATH` line per file, in path order as `LC_ALL=C sort -k 2` sorts them:

- each original binary file in `orig/`, and each [motion file](#motion-files);
- each repeated event's file, at the hash of the event that it repeats;
- each linked source under `build/`, from both full and stub builds, except a `gen/` range's;
- each `.PRS` binary's image, `build/SONICADV/NAME.BIN`.

A rebuilt file such as `build/SONICADV/STG01.PRS` is checked against its original's line. A `gen/` range's linked source has no line: the splice checks its bytes against the original. [`tools/sums.py`](tools/sums.py) checks that the file lists exactly these, in order. [What passing means](CONTRIBUTING.md#what-passing-means) says when a line may change.

## Tools

The Python command-line tools under `tools/` share one contract, which `tests/test_cli.py` checks. Each tool runs from the repository's root. With `-h`, it prints its usage and exits 0. If its parser or its own check refuses the command line, the tool exits 2, with a `usage:` line and a `TOOL: error:` line. On a handled failure, including a path that it can't use, the tool exits 1 and names each problem on a line that opens `TOOL: `.
