# Regions

This is a design proposal: how one tree holds every release of the game. None of it is on `main` yet. `main` builds the Japanese release, version 1.007. The US release, 1.005, and the European release, 1.003, each build byte for byte on a branch of their own, `regions/us` and `regions/eu`, which aren't published. The numbers here were measured on those three trees in December 2026.

- **The proposal:** [Summary](#summary), [Releases](#releases), [How the releases differ](#how-the-releases-differ).
- **The design:** [Selecting a region](#selecting-a-region), [Region data](#region-data), [Source text](#source-text), [One region's view](#one-regions-view), [Tags](#tags), [Tools and build files](#tools-and-build-files), [Checks](#checks), [Ports](#ports).
- **Why this one:** [Evidence](#evidence), [Alternatives](#alternatives), [Other projects](#other-projects).
- **Getting there:** [Migration](#migration), [After the migration](#after-the-migration), [Open decisions](#open-decisions), [Risks](#risks).

## Summary

- **One tree builds every release.** `make REGION=us` picks one, and Japan stays the default. No release lives on a branch.
- **A source exists once.** Where releases differ, `#if REGION` blocks hold each one's lines, in the file, at the place they differ ([Source text](#source-text)).
- **Everything else a release owns lives in `config/<region>/`:** its image tables, offsets, checksums, compiler routes and addresses. A region can name a parent and keep only what differs from it, so Europe holds about 30 files ([Region data](#region-data)).
- **A tool prints any source as one region compiles it.** That view is for reading, and it proves the migration without a compiler ([One region's view](#one-regions-view)).
- **It was built before it was proposed.** A prototype merged all 1,032 sources that differ: 8,886 blocks, and 70,705 more lines than the US text alone, 7% of the tree's C. Each region's compilers then built that one text into every function of that region's release ([Evidence](#evidence)).
- **A file per region costs more.** Whole-file copies would keep 590,779 lines twice to hold 100,488 lines that differ, and 466 of the copied files would differ in one function ([Alternatives](#alternatives)).
- **The migration is three commits:** region selection with Japan alone, then US, then Europe. Each keeps Japan's build byte for byte ([Migration](#migration)).

## Releases

| `REGION` | Release | Product | Disc dated | The game's C is built by | Image tables |
|---|---|---|---|---|---:|
| `jp` | Japan 1.007 | HDR-0001 | 1998-12-10 | SHC 5.0: R32, and R10 for most of the SDK | 254 |
| `eu` | Europe 1.003 | MK-51000-50 | 1999-09-09 | SHC 5.1 R03 | 255 |
| `us` | US 1.005 | MK-51000 | 1999-10-05 | SHC 5.1 R03 | 255 |

The rows are in the order of the dates in the discs' headers, and that order matters to the design. Europe 1.003 is an earlier build of the code the US release shipped four weeks later: it differs from US in 11 sources, and where it does, some of its text is still Japan's.

Three more retail releases are known and not started: the US Limited Edition, 1.002, dated 1999-06-04; US 1.004, 1999-08-12; and the Japanese International release, 1.003, 1999-09-20. All three fall between Japan and US 1.005. A design that only fits three releases isn't enough.

## How the releases differ

The three trees hold 8,227 paths between them.

| Paths | Count |
|---|---:|
| The same in all three | 5,905 |
| Japan's differs, and US and Europe share one | 1,811 |
| All three differ | 283 |
| Only in US and Europe | 176 |
| Only in Japan | 48 |
| Japan and US share one, and Europe's differs | 3 |
| Only in Europe | 1 |

**Tables differ throughout.** Every address moved, so of Japan's 721 image tables all but five differ from US's. Europe is another matter: it is so close to US that only 21 image tables, 3 offsets tables and two of the port's tables hold a real difference.

**Sources mostly don't.** Between Japan and US, 1,159 sources differ, 82 of them only in US and 38 only in Japan. The text of 2,604 function bodies differs, comments aside, out of 11,392 in the files that differ. Japan's build holds 17,754 functions. The differences are spread thin:

| A `.c` file that differs holds | Files |
|---|---:|
| Exactly one function that differs | 466 |
| More than one, under a quarter of its functions | 158 |
| A quarter to a half | 139 |
| Half or more | 78 |

**About half the differences are the compiler's.** Japan's C was written to make SHC 5.0 produce the original instructions, and the tree carries about 8,000 `@hack` tags for it. SHC 5.1 allocates registers differently, so the same behavior often needs another spelling. In a random sample of 70 functions that differ, 41 hold such a lever and 34 hold a change in what the game does: 17 of those are localization, 9 a newer SDK library, and 8 game logic. 46 of the 70 differ by 10 lines or fewer.

**Some of them needn't differ.** Each tree's text was compiled with the other release's compiler. Of 1,978 functions whose text differs, 549 need only one text, because one release's text also builds the other's code: for 490 of them, US's text builds Japan's too. The other 1,429 need two. The test compiled whole files, so a function's neighbors count against it.

**Headers differ too.** 86 headers differ between Japan and US. US inserts entries into `enum game_mode` and three menu enums, so later values shift; five game constants change; 18 script headers gain a language dimension; and the SDK's structs follow a newer library. None of the game's own structs changes size.

**A file isn't always the same unit.** 24 of the paths only some releases have are the same code under another object boundary: US links `src/object/object_tasks.c` as its own object, and Japan holds the same 32 functions inside `src/object/common.c`. Europe draws one more boundary, splitting `src/system/helpers.c` out of `util.c`.

**Europe against US** is 11 sources, in which about 10 functions' own text differs, and the tables above.

## Selecting a region

`config/regions.txt` names the releases, one row each, in the order of their dates:

```
# REGION  macro          release       product      dated       parent
jp        REGION_JAPAN   Japan 1.007   HDR-0001     1998-12-10  -
eu        REGION_EUROPE  Europe 1.003  MK-51000-50  1999-09-09  us
us        REGION_US      US 1.005      MK-51000     1999-10-05  -
```

`make REGION=eu` selects a row. `REGION` joins the build's settings, and `jp` is its default, so every command in [README.md](README.md#build) means what it means today. The variable and the names are the ones the Sonic Adventure 2 tree uses.

The build hands the choice to every compiler as numbers: `REGION` is the selected row's place, and each row's macro is its own place.

- **SHC** takes them in the `-define` it already gets: `-define=DREAMCAST,REGION=1,REGION_JAPAN=0,REGION_EUROPE=1,REGION_US=2`.
- **The assembler** takes `-assigna=REGION=1`, which its own conditional reads: `.AIF \&REGION EQ 0`. Eight assembly sources differ between Japan and US, by 3 to 31 lines each.
- **GCC** takes the same names as `-D` for the [ports](#ports).

A release's place can change when an earlier release is added. Nothing stores the numbers, so nothing else changes.

## Region data

Everything a release owns that isn't source text moves under one directory.

```
config/
    regions.txt
    asms.txt declarations.txt dreamcast.mk imports.txt kept.txt parts.txt
                            the same for every release, as today
    compilers.mk            the machinery every release shares
    jp/
        compilers.mk        routes and flags: which SHC builds which source
        images.txt          the addresses tools/images.py holds as constants today
        SHA256SUMS
        1st_read/ adv00/ ... loader/     splits.txt, symbols.txt, data.txt and the port's tables
        offsets/            Japan's own offsets tables
    us/                     the same shape: 255 image directories
    eu/                     parent us: only what differs from it
        images.txt SHA256SUMS
        1st_read/ adv02/ advertise/ al_main/ ...
        offsets/
offsets/                    the offsets tables every release shares
```

A file is read from the region's directory, then from its parent's, and an offsets table last from `offsets/`. Japan and US have no parent: five tables of one would serve the other. Europe names `us`, and then holds 21 image tables, 3 offsets tables, two of the port's tables, its addresses and its checksums. A release yet to come names the release it is nearest to.

| Data | Today | Size, Japan / US | Differs how |
|---|---|---|---|
| Image tables | `config/<image>/` | 254 / 255 directories, 721 / 723 tables | All but five, Japan to US. 21, US to Europe. |
| Offsets tables | `offsets/` | 1,341 / 1,422 files | 1,020 are the same in all three. Japan keeps 321 of its own, US 402, and Europe 3 more. |
| Checksums | `SHA256SUMS` | 6,522 / 6,476 lines | Japan and US share 666 lines. |
| Compiler routes and flags | `config/compilers.mk` | 353 / 418 lines | Throughout. US and Europe share one file. |
| Addresses and section extents | constants in `tools/images.py` | about 54 addresses | All of them, Japan to US. About 12, US to Europe. |
| The disc's files | `tools/images.py` | 258 / 257 originals | `LOADER.BIN` is Japan's alone. Europe's disc names its directory `SONICAD`, not `SONICADV`. |
| The port's tables | `kernel.txt`, `order.txt`, `heat.txt` | Japan's measurements | Carried unchanged into US; see [Ports](#ports). |

`build/` holds one region at a time. A stamp there records which, and `make` stops when it is asked for another: clean first, or keep a second checkout. Builds of two regions side by side in one checkout would need `build/<region>/`. The makefiles name a path under `build/` about 850 times, and the two tests that run them about 800 times. It can come later if switching proves a nuisance.

## Source text

A source has one path and one text. Where releases differ, a block holds each one's lines:

```c
    case MENU_CHOOSE:
        work->tint = 0xffffffff;
        work->scale_x = work->scale_y = 1.0F;
#if REGION <= REGION_JAPAN
        switch (menu->kind) {
        case MENU_ROW:
#else
        moved = FALSE;
        switch (menu->kind) {
        case MENU_ROW:
        case MENU_GRID:
#endif
            work->cursor_color =
```

That is `menu_step` in `src/hud/menu.c`, as the prototype wrote it. Europe and US gained a grid menu; Japan has none. The same function holds a lever only Europe needs:

```c
#if REGION == REGION_EUROPE
    /* @hack redundant: the store again, never run, which weighs
     * COLUMN_ITEM_COLOR's use so that it takes R12 and CURSOR_ITEM_COLOR R8
     * (MOV.L into R8 at 0x8c0a60ee); without it, 9 of 536 words differ */
    if (0) {
        work->item_color = COLUMN_ITEM_COLOR;
    }
#endif
```

### Tests

A test compares `REGION` with one release, and says up to which release the older text holds.

| Test | Its lines belong to |
|---|---|
| `#if REGION <= REGION_JAPAN` | Japan 1.007, and nothing later |
| `#if REGION > REGION_JAPAN` | every release after Japan 1.007 |
| `#elif REGION <= REGION_EUROPE` | of what is left, the releases up to Europe 1.003 |
| `#if REGION == REGION_EUROPE` | Europe 1.003 alone; `!=` for all but it |

Naming the last release with the older text makes a new release take the newer lines unless a block says otherwise. The three releases yet to come all date from 1999, months after Japan, so that is the likelier side for them in the 8,864 blocks that tell Japan from the rest. An ordered test also stays one comparison however many releases the tree holds, where a test of names would grow into a list.

`tools/guards.py` checks the tests as it checks `NONMATCHING`'s: these four forms and no others, and every name a row of `config/regions.txt`. The check matters, because a preprocessor reads a misspelled name as 0, which is Japan.

Across the three trees the prototype wrote:

| Blocks | Count |
|---|---:|
| Open with `#if REGION <= REGION_JAPAN`: Japan's lines, most with an `#else` | 6,475 |
| Open with `#if REGION > REGION_JAPAN`: lines Japan lacks | 2,389 |
| Tell US from Europe | 22 |
| All | 8,886 |

13 of the blocks have a third arm, and 8 of the 22 single Europe out.

### Where a block may sit

A block holds whole lines, and its arms must be text a preprocessor can take or leave:

- not part of a comment, or of a line continued with a backslash;
- not part of assembly text: SHC hands a `#pragma asm` block and the body of a `#pragma inline_asm` function to the assembler unread, so a block there encloses the whole unit. The compiler taught this one: five sources failed to build until their blocks moved out;
- whole conditionals of other switches, such as an `#ifdef NONMATCHING` with its `#else` and `#endif`;
- whole statements, so that each arm reads as code and `clang-format` leaves it alone.

Blocks stay in place, around the lines that differ, however many a function holds. An event script reads well that way: each of its blocks is a voice number and a message, once per release. The numbers in this document are for blocks in place everywhere. Where half or more of a function or a table would sit in blocks, writing it whole per release, one copy per arm, can read better, and that is a judgment for whoever edits it. Applied to every such function and table, it would write 214 of them whole, for 424 fewer blocks and 1,712 more lines. The [alternatives](#alternatives) give the numbers for a stricter rule.

### Headers, and files only some releases have

A header takes blocks like any source: an enum's inserted entries, an array's extra dimension, a struct of the newer SDK library.

A file that only some releases have is just a file. No rule selects it: a release compiles the sources its own `splits.txt` rows name. The check that every source has a row asks it of the selected region's tables, and a file may say which releases link it.

Where releases draw an object boundary differently, the import keeps both texts: Japan's 32 functions stay in `common.c` inside a block, and `object_tasks.c` holds US's. That is the one place text is doubled, and [After the migration](#after-the-migration) says how to undo it.

### What it costs

The tree already works this way. `NONMATCHING` switches the [ports'](PORTS.md#switches) text in 1,776 conditionals across 599 files. Region blocks are five times as many.

1,851 of the blocks hold an `@hack`: they exist for a compiler, not for the game. They are the cost a reader pays, and no layout removes it, since the text has to differ. The blocks put it where it can be seen and counted, and each lever that one spelling can serve for both compilers removes a block for good.

## One region's view

`tools/regions.py --view us src/hud/menu.c` prints a source as US compiles it: the lines of the arms US takes, and no region test. `--view` on a directory writes a tree of them under `build/`.

- **Reading.** Someone who wants to read one release reads its view.
- **Proving the migration.** Each region's view of a merged source must equal that region's branch file, byte for byte. That needs no compiler and no disc. It holds for every source the prototype wrote.
- **Tools.** The tools read C through `tools/csource.py`, which already picks a side of `#ifdef NONMATCHING`. It picks a region's arms the same way.

No source uses `__LINE__` or `__FILE__`, so the lines a test adds can't reach the code.

## Tags

A tag's evidence is one release's. An `@hack` cites an address and says how many words differ without it; an `@asm` or `@bug` cites addresses ([TAGS.md](TAGS.md)). On the US branch, 6,436 of the 7,792 `@hack` comments are Japan's, word for word, and still cite Japan's addresses in functions that sit elsewhere in US.

- **A citation with no name is Japan's.** That is what the shared comments already say, so none of them changes.
- **A citation of another release names it:** `(us 0x8c0a61ae; 21 of 536 words differ)`. The import stamps the comments the US and Europe branches wrote.
- **`tools/tags.py` checks each address against its own release's `symbols.txt`.** Today it checks `@asm` tags against one release.

Whether a lever written for SHC 5.0 is still needed under 5.1, in text both share, isn't known. 1,470 functions with one text for Japan and US carry an `@hack`.

## Tools and build files

One `tools/` and one `Makefile` build every release, and what a release needs is data. The US branch changed the makefiles and ten tools. Read against Japan's, most of the changes are generalizations Japan's build takes as they are; these aren't.

| Where | What the US branch did | What one tree needs |
|---|---|---|
| `Makefile` | Made SHC 5.1 R03 the compiler of every route that doesn't name one | The default per route as a variable `config/<region>/compilers.mk` sets |
| `Makefile` | Turned "this source has no row in any `splits.txt`" from an error into a warning, for the loader's sources | The error again, asked of the region's own tables |
| `config/compilers.mk` | Rewrote the routes and flags | One file per region, and the shared functions in one place |
| `tools/images.py` | Replaced every address | `config/<region>/images.txt` |
| `tools/memory.py` | Computes the movie's work size from macros Japan's `movie.c` doesn't define | Take `WORK_SIZE` where a source defines it |
| `tools/data.py` | Relaxed "data starts on 8 bytes" to 4, which is SHC 5.1's rule | The alignment per route |
| `tools/progress.py` | Counts 248 programs as a constant | Count the region's images |
| `engine/native/shim.c` | Edited the list of events that share an image | Generate the list from the region's data |
| Seven test files | Assert US's addresses, counts and file names | Read them from the region's data |

`tools/link.py` is the one change that isn't settled by reading: it writes zeros instead of fill bytes past a code row's last byte. A build of Japan decides whether that holds for Japan.

## Checks

- **`make check REGION=<region>`** compiles every source and checks each object against the region's `SHA256SUMS`. It needs SHC and no disc, as today. CI runs it once per region.
- **`make all REGION=<region>`** links and checks every image against that region's disc.
- **`make lint` and `make test`** run once, and the tools that read region data run per region. Lint fails on the two branches today, and passing it for every region is part of the migration.
- **Without SHC**, a contributor can still run the tests and lint, and read or diff any region's view. A change to shared text is checked for every release by CI.

Shared text doesn't make releases independent of each other. 1,157 functions whose text is the same in Japan and US still failed the cross-compile above, because something else in their file differs. Only a build of each region shows what an edit does, which is why CI builds them all.

## Ports

`make dc` and `make pc` build Japan's text, with Japan's tables, from a Japanese disc, and keep doing so. A port's C, tables, offsets and disc must be one release's, so the ports take `REGION` like everything else. Only `jp` works at first.

- `kernel.txt`, `order.txt` and `heat.txt` are measurements of Japan's build. The branches carried them along untouched.
- 28 files that test `NONMATCHING` in Japan's tree don't in US's: the US text rewrote them without the port's side.
- The port's replacements for `model.src` and `njSprite.src` follow Japan's assembly, and both differ in US.

Porting another release is its own piece of work. Until then `make dc REGION=us` stops and says so.

## Evidence

**The merge.** A prototype reads each source's three texts and writes one. It is mechanical: it places every run of lines that differs in a block, and widens the block until it obeys the rules [above](#where-a-block-may-sit). It isn't in the tree.

| | |
|---|---:|
| Sources merged: every `.c` and `.h` that differs and that two releases or more have | 1,032 |
| Lines that differ, in 12,571 runs | 100,488 |
| Blocks | 8,886 |
| Lines inside blocks | 114,848 |
| Lines of tests, `#else` and `#endif` | 23,489 |
| The merged text, against 611,869 lines of US's text alone | 682,574 |
| Blocks inside a function or a table | 6,321 |
| Blocks inside another conditional | 308 |
| Sources with one block / 2 or 3 / 4 to 10 / more | 162 / 261 / 358 / 251 |

Every region's view of every merged source equals that region's file, byte for byte.

**The compile.** The merged sources were laid over each release's tree and compiled with that release's own compilers and flags, plus the region's `-define`. Each function's code was then looked for in the release's original images.

| Region | Sources | Compiled by | Functions found | Bytes found |
|---|---:|---|---:|---:|
| `jp` | 3,175 | R32 2,758, R10 416, R26 1 | 16,116 of 16,116 | 4,236,046 of 4,236,046 |
| `us` | 3,179 | 5.1 R03 3,172, and 7 by Japan's | 15,726 of 15,726 | 4,123,584 of 4,123,584 |
| `eu` | 3,180 | 5.1 R03 3,173, and 7 by Japan's | 15,723 of 15,723 | 4,123,006 of 4,123,006 |

These are the totals of the three unmerged trees, and each of the 17,754, 17,446 and 17,444 functions scored as it does there. Functions under 12 bytes are too small to look for and are in the second set of counts only.

**What that doesn't show.** The functions were found in the images; the images weren't linked from the merged text. One of Japan's sources takes a route the measuring harness can't build, and two data-only sources of US's didn't compile under it for want of a generated file. The migration's own proof is `make all` for each region.

**The assembler.** A short source with an `.AIF` on `REGION` was assembled under `-assigna=REGION=0` and `=1`, each time to the instruction its arm holds.

## Alternatives

**A file per region.** This was the first idea: a shared tree, a directory per region for the files that differ, and a build that takes a region's file before the shared one. Europe needs a chain, taking its own file, then US's, then the shared one.

- It keeps every file that differs twice. Japan's text of the 1,032 files is 590,779 lines, kept beside US's 611,869, to hold 100,488 lines that differ. 466 files would be copied for one function each.
- The copies drift. An edit to a function both copies share has to be made twice, and nothing shows a reader that it was. A tool can list the functions that are allowed to differ and fail on the rest; then the tool is what holds the tree together.
- It hides what a reader wants most. `src/hud/menu.c` shows one release, and nothing in it says another text exists.
- It can't say "Europe's text here is still Japan's".
- The build finds a source by its one path, as do the 18 tools that parse C. Each would need the search order.

It does keep every file free of preprocessor lines, and for data it is right: `config/<region>/` is this idea.

**Whole functions per region.** Keep one file, and write a function twice as soon as it differs in more than a few places. With "more than three blocks, or half its lines" as the rule, the prototype wrote 594 functions and tables whole, 5,517 blocks in all, and the merged text grew by 148,046 lines, twice what blocks in place cost. Two copies of a 700-line event script drift the same way two files do.

**A file of variants beside each source.** `menu.c` would hold the shared text, and `menu.jp.c` Japan's versions of the functions that differ, spliced in by the build. It reads cleanly and keeps the copies small. But the text a compiler sees exists in no file, so every tool, editor and error message needs the splice, and a one-line difference still copies a function. No project found does it.

**Branches, or patches.** A branch per release is where the work stands now. Every fix to shared code has to be merged three ways for as long as the project lives, and the Sonic 2 disassembly's release branches show how that goes: they are 89 commits behind its `master`.

**Tests by name.** `#if REGION == REGION_JAPAN` is the plainest test for three releases. With six it becomes a list of names in thousands of places.

## Other projects

Every matching decompilation surveyed that holds several releases keeps one source tree and selects a release when it builds. Counts are from their default branches in December 2026.

| Project | Releases | How their code differs | Their data |
|---|---:|---|---|
| [sm64](https://github.com/n64decomp/sm64) | 5 | `#ifdef VERSION_*` in 158 of 631 files; five audio files kept whole per release | `sm64.<version>.sha1`, `build/<version>/` |
| [oot](https://github.com/zeldaret/oot) | 16 | An ordered `OOT_VERSION`, tested by `<` and `>=` alone, in 245 of 1,665 files | `baseroms/<version>/` |
| [papermario](https://github.com/pmret/papermario) | 4 | `#if VERSION_*` in 318 of 6,193 files | `ver/<version>/` |
| [tww](https://github.com/zeldaret/tww) | 4 | An ordered `VERSION` in 458 of 1,400 files | `config/<id>/` |
| [sotn-decomp](https://github.com/Xeeynamo/sotn-decomp) | 10 | Conditionals in 454 files, and 43 files kept whole for the release a second compiler builds | `config/*.<version>.*` |

- **Blocks in place are the norm.** By a rough count, 70% to 93% of those projects' version conditionals sit inside a function or a table, and 3% to 10% wrap a whole function. Whole files per release are exceptions, kept for rewrites.
- **Ordered tests are where the larger ones ended up.** oot settled on them in its [pull request 2199](https://github.com/zeldaret/oot/pull/2199), noting that readers have to know the order.
- **Copies drift there too.** sm64's `port_sh.c` opens with a note to merge it with `port_eu.c`. A proposal to give pokecrystal a directory of files per language drew the objection that every script change would have to be made in each ([issue 626](https://github.com/pret/pokecrystal/issues/626)).
- **None has this tree's problem at this size.** Where a release is built by another compiler, those projects look for one text that satisfies both, and fall back to a block or a second file for the rest. None reports anything near 2,604 functions.

## Migration

Three commits, each of which leaves `make all` and `make check` giving Japan's bytes.

**1. Region selection, with Japan alone.** `REGION`, `config/regions.txt` with one row, Japan's tables under `config/jp/`, its routes in `config/jp/compilers.mk`, the addresses out of `tools/images.py`, and the tools reading through the region. The US branch's generalizations of the tools come along, and its forks become the parameters [above](#tools-and-build-files). About 730 tables move, and about 40 makefiles, tools and tests change. Japan's build is the proof: the same bytes as before.

**2. US.** `config/us/`: about 720 tables, 400 offsets tables, its routes, addresses and checksums. Then the 82 sources only US has, and the merge of every source that differs, about 1,030 of them. A reviewer can't read a commit of that size, and doesn't need to. Three checks carry it:

- every source's `jp` view equals the file before the commit, and its `us` view equals the branch's;
- `make all` builds every image of both releases from an empty `build/`, each against its disc;
- `make check` passes for both in CI.

**3. Europe.** `config/eu/`, about 30 files, and the blocks in its 11 sources, `helpers.c` among them. The same three checks.

README.md and TOOLCHAIN.md change in the commit that makes them wrong. Between them they hold some 60 to 100 statements that are true of Japan alone, most of them in TOOLCHAIN.md. This file's design becomes a Regions section there, and this file goes.

**The branches' history isn't merged.** Their 2,388 commits are a working record. Their tables open with a generated line, which in 252 tables names a script by its path on the build machine, and 13 comments in `config/compilers.mk` cite notes that aren't in the tree. The import drops the lines and rewrites the comments. The script that derived Europe's tables from US's moves into `tools/`, since the next release will want it.

## After the migration

Each of these is optional, and each removes text. CI builds every region by then, so each is checked for all of them.

- **One text where one serves.** The 549 functions above lose their blocks: take the text that builds both, and let the build confirm it.
- **One object boundary where one fits.** `helpers.c` starts on a multiple of 32 bytes in all three releases' images, and Japan's and US's code runs up to it with no fill between, so the split should hold for all three. The 24 paths split or merged between Japan and US are candidates of the same kind. Each needs a build to confirm it, and each one that holds removes a doubled text.
- **Event scripts as tables.** 2,324 of the blocks are in event scripts, and nearly all are a voice number and a message. A table per release would replace them.
- **Levers.** Removing a Japan-era `@hack` from a function 5.1 also builds shows whether 5.1 needs it.
- **The ports for other releases**, and `build/<region>/`.

Adding a release is a row in `config/regions.txt`, a directory that names the nearest release as its parent, and blocks where its text differs. It starts on the newer side of every existing block and is corrected from there.

## Open decisions

1. **The name.** `REGION` and `jp`, `eu`, `us` match the Sonic Adventure 2 tree and the branches. But a region will hold more than one release here: US 1.004 and 1.005 are both `us`. The recommendation is to keep `REGION` and give later releases a longer name, `us-1.004`. The alternative is to call the choice a version from the start.
2. **Japan's tables.** Moving them under `config/jp/` is about 730 renames, and after it no release is special. Leaving them where they are costs nothing now and makes Japan an exception in every tool. Recommended: move them.
3. **Blocks in place, or whole functions.** In place is recommended: 8,886 blocks and 70,705 lines, against 5,517 blocks and 148,046 lines.
4. **The branches.** Recommended: don't publish them, and credit the work in the commits.
5. **CI.** Every region on every pull request is three SHC jobs where there is one. The alternative is Japan on pull requests and the rest on `main`.
6. **The ports.** Whether US and Europe ports are wanted decides whether their port tables get measured.
7. **Europe's disc directory.** The European disc names it `SONICAD`, and the `regions/eu` build reads `orig/SONICADV/`. Recommended: make the name region data, so each disc is laid out as it is.
8. **How far to reconcile before US lands.** Recommended: not at all. After the migration CI checks each reconciliation for every region; before it, nothing does.

## Risks

- **The merged tree hasn't been linked.** The evidence is per function. The migration's second commit is where `make all` has to pass for two releases at once.
- **The tool changes were classified by reading them.** Japan's build under the merged tools is the test, and `tools/link.py` is the likeliest to fail it.
- **Lint doesn't pass for US or Europe today.** How much work that is hasn't been measured.
- **The order is by date, and development may not have been a line.** If a release turns out to sit off it, its blocks use `==`.
- **Blocks are noise.** 251 sources carry more than ten. The view helps a reader of one release. It doesn't help someone editing the shared text, who sees them all.
