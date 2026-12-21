# Sonic Adventure build. See README.md and TOOLCHAIN.md

.DEFAULT_GOAL := all

## CC=command: use this C compiler instead of cc
## WIBO=path: use this wibo instead of downloading one
WIBO ?= tools/wibo-i686
## R10=dir: use this SHC v5.0r10 instead of downloading it
R10  ?= tools/shc-v5.0r10
## R26=dir: use this SHC v5.0r26 instead of downloading it
R26  ?= tools/shc-v5.0r26
## R32=dir: use this SHC v5.0r32 instead of downloading it
R32  ?= tools/shc-v5.0r32
# R10, R26 and R32 are releases of SHC 5.0. The setting for SHC 5.1's
# Release 03 names its version too, so that no one takes it for one of 5.0's
## V51R03=dir: use this SHC v5.1r03 instead of downloading it
V51R03 ?= tools/shc-v5.1r03
# tools/link.py and tools/relink.py run R32's asmsh, lnk and cnvs under wibo
export WIBO R32
## REGION=region: build this region of config/regions.txt's instead of Japan's
REGION ?= jp
# tools/regions.py reads the build's region from REGION, for each tool that
# reads a source
export REGION
## SH_ELF=dir: use this sh-elf toolchain instead of building one
SH_ELF ?= tools/sh-elf
## AICAFLOW=dir: play the sound through this AICAflow checkout
## AICAFLOW_REPORT=1: with AICAFLOW, the sound's counts on kos-tool's console
## AICAFLOW_SFX_ONLY=1: with AICAFLOW, the music and the voices silent
## V=1: print commands, bytes by category and relink's stand-ins
VERBOSE := $(filter-out 0,$(V))
## SEARCH=1: have dc-order search the warm rows' whole block too
## PACK=1: have dc-order lay the warm rows with no byte free among them
## QUICK=1: have dc and dc-disc skip the checks of the link
Q := $(if $(VERBOSE),,@)
# $1 as one shell word, whatever it holds, as a person's .gdi name, PYTHON or
# REGION may
quoted = '$(subst ','\'',$1)'
## PYTHON=path: run this Python interpreter instead of python3
# pyenv's python3 is a shim that runs pyenv's scripts before each Python it
# starts, some 0.65 s on a Mac, and a build starts Python thousands of times.
# PYTHON names the interpreter itself, and changes nothing else: PATH stays
# as it is for every other tool, and each command's record holds python3
# whatever PYTHON is (recorded), so setting it builds nothing again
python_cmd := $(if $(value PYTHON),$(call quoted,$(value PYTHON)),python3)
# Python bytecode for tools/ goes under build/, not beside the sources.
# make before 4.4 passes no exported variable to $(shell), so a $(shell)
# that runs Python sets it there too
export PYTHONPYCACHEPREFIX := build/pycache
python = PYTHONPYCACHEPREFIX=$(PYTHONPYCACHEPREFIX) $(python_cmd)

# Check the host before building, testing or formatting. Name each
# missing tool. README.md#build lists the requirements and links to the
# PC build instructions. File targets skip this check. make -n
# checks the versions of make and Python, and no command. It still writes
# build/deps.mk, build/expected.txt, build/checked.txt, each record, CC's
# stamp and the inventories, and, with sha256sum, the stamps of the tools in
# place. For DC_GOALS it updates build/dc/pairs.txt. macOS's own make is
# 3.81, so the stop on make's version says how a Mac gets a later one
ifeq ($(filter grouped-target,$(.FEATURES)),)
$(error the build needs GNU make 4.3 or later, and this is $(MAKE_VERSION); on macOS, brew install make and run gmake; see README.md#build)
endif

# What this host builds. uname's system and machine name it, and MACOS is
# set where the system is macOS, whichever its processor. The build runs
# SHC, a 32-bit Windows program, under wibo on Linux on x86 alone, so it
# runs no SHC on macOS: RUNS_SHC is empty there and set on every other
# host, and WIBO changes nothing there. A make there that names one of
# MATCHING_GOALS, the matching build's goals, stops before it reads a table
# or writes a file, under make -n too, and one that names a file of
# MATCHING_FILES stops once the lists below give them. No other goal there
# fetches or runs wibo or SHC, or writes a stamp of either: a rule that
# depends on one stops make with the same message, which then names the
# file the rule reached
HOST     := $(shell uname -sm)
MACOS    := $(filter Darwin,$(firstword $(HOST)))
RUNS_SHC := $(if $(MACOS),,yes)
MATCHING_GOALS := all check progress relink shift offsets accept
# The command as make knows it: its own name, then the goals
TYPED    := $(strip $(notdir $(MAKE)) $(MAKECMDGOALS))
# $(call no_shc[,FILE]) is the message that refuses the matching build. It
# names macOS, the one host that runs no SHC, and FILE where a rule, not a
# goal, asked for it. A # outside a function call would open a comment, so
# $(strip) keeps README.md#build whole
no_shc    = $(strip $(TYPED): $(1:%=%:) the matching build needs Linux on x86, where wibo runs SHC, and this is macOS; see README.md#build)
# $(call refuse_matching,NAMES) stops a make that names one of NAMES where
# the host runs no SHC
refuse_matching = $(if $(RUNS_SHC),,$(if $(filter $1,$(or $(MAKECMDGOALS),all)),$(error $(call no_shc))))
# Two texts the host gives make. HELP_HOST is the row make help ends with
# on macOS: its label, a colon and its text, as a ## line gives a
# variable's. WITHOUT_DISC is what the stop for a missing disc ends with: a
# line break, then the line that names a goal the host builds without the
# disc, make check where it runs SHC and no goal is one of DC_GOALS, and
# make dc-check where it runs none or one is
ifneq ($(MACOS),)
HELP_HOST := not on macOS: $(MATCHING_GOALS)
endif
define WITHOUT_DISC

  Without the disc, $(if $(if $(DC_GOALS),,$(RUNS_SHC)),make check checks the linked sources it can build,make dc-check builds and sums the port's objects that need none).
endef
# macOS runs an x86-64 make under Rosetta 2, where uname names an Intel
# Mac, so the make would install that Mac's wheels and build its tools, to
# run under Rosetta 2 in turn. The build runs nothing under it:
# sysctl.proc_translated is 1 in a process it translates, and such a make
# stops, whatever its goal
ifneq ($(MACOS),)
ifeq ($(shell sysctl -n sysctl.proc_translated 2> /dev/null),1)
$(error $(TYPED): the build needs a native make, and this one runs under Rosetta 2; see README.md#build)
endif
endif
$(call refuse_matching,$(MATCHING_GOALS))
# WHEEL is the platform tag of the clang-format and clang-tidy wheels make
# installs on this host. tools/SHA256SUMS pins a pair for x86-64 Linux and
# for macOS on each of its processors, and any other host has no WHEEL:
# there make lint and make format stop with no_wheel before they read a
# table or write a file, and the rule that installs the wheels stops with it
# too, whatever goal reaches it
ifeq ($(HOST),Linux x86_64)
WHEEL := manylinux_2_27_x86_64.manylinux_2_28_x86_64
else ifeq ($(HOST),Darwin arm64)
WHEEL := macosx_11_0_arm64
else ifeq ($(HOST),Darwin x86_64)
WHEEL := macosx_10_9_x86_64
endif
no_wheel  = $(strip $(TYPED): clang-format and clang-tidy need x86-64 Linux or macOS, whose wheels make pins, and this is $(HOST); see README.md#build)
ifeq ($(WHEEL),)
ifneq ($(filter lint format,$(MAKECMDGOALS)),)
$(error $(no_wheel))
endif
endif

# MAKEFLAGS opens with the single-letter flags, n among them under make -n.
# Read it before the line below adds to it: make 4.3 keeps the addition as
# written, so without single-letter flags MAKEFLAGS would open with
# --no-builtin-rules, and its n would read as make -n
DRY_RUN    := $(findstring n,$(firstword -$(MAKEFLAGS)))
# The tree states every rule it uses: a built-in rule such as %: %.c could
# chain onto the generate rule for a file a stale dependency file names
MAKEFLAGS += --no-builtin-rules
ifneq ($(shell $(python) -c 'import sys; print(sys.version_info >= (3, 8))'),True)
$(error the build needs Python 3.8 or later, as $(or $(value PYTHON),python3))
endif
# Each setting make help lists that changes an output has a stamp, so a
# change rebuilds what it built. Another setting on the command line has
# none, and its outputs would pass for make's own, so make refuses it, but
# MAKE, HUNG and GRACE, which change no output. SEARCH and PACK change none
# either: they change which tables make dc-order writes. Nor does PYTHON,
# which names the interpreter that runs the same tools. AICAFLOW has no
# stamp either: the objects it changes name its file among their
# prerequisites and its flag or its member in their commands' records
# (dc.mk), as those AICAFLOW_REPORT and AICAFLOW_SFX_ONLY change hold
# their flags. QUICK is in the link's recipe, whose record links again where
# it changes. REGION has build/region.txt, which rebuilds nothing: it stops
# a make of another region. Change a setting in the file that sets it
SETTINGS := CC PYTHON WIBO R10 R26 R32 V51R03 REGION SH_ELF AICAFLOW AICAFLOW_REPORT AICAFLOW_SFX_ONLY V SEARCH PACK QUICK MAKE HUNG GRACE
GIVEN := $(foreach v,$(.VARIABLES),$(if $(filter command line,$(origin $v)),$v))
ifneq ($(filter-out $(SETTINGS),$(GIVEN)),)
$(error $(filter-out $(SETTINGS),$(GIVEN)): make takes no such setting; make help lists those it takes)
endif
# Validate REGION before constructing any path or running a parse-time tool.
# make before 4.4 passes no exported variable to $(shell), so every $(shell)
# that runs a project tool passes TOOL_ENV, which names both PYTHONPYCACHEPREFIX
# and REGION. An empty or malformed REGION stops here so no rule can fall back
# to another release or scan all of offsets/.
ifeq ($(strip $(REGION)),)
$(error REGION is empty; config/regions.txt names the supported regions)
endif
ifneq ($(REGION),$(strip $(REGION)))
$(error REGION='$(REGION)': surrounding whitespace is not allowed)
endif
ifneq ($(words $(REGION)),1)
$(error REGION='$(REGION)': must name one region of config/regions.txt)
endif
TOOL_ENV := PYTHONPYCACHEPREFIX=$(PYTHONPYCACHEPREFIX) REGION=$(call quoted,$(REGION))
# What each compiler defines for the build's region: REGION, its row in
# config/regions.txt, and each region's macro, its own row
# (TOOLCHAIN.md#regions). tools/regions.py --defines gives them as SHC's
# -define takes them, and names a REGION that has no row. REGION_CPP is the
# same as a C preprocessor's options
REGION_DEFINES := $(shell $(TOOL_ENV) $(python_cmd) tools/regions.py --defines)
ifneq ($(.SHELLSTATUS),0)
$(error REGION=$(REGION): tools/regions.py --defines failed)
endif
REGION_CPP = $(addprefix -D,$(subst $(comma), ,$(REGION_DEFINES)))
# The build's region's own files lie in directories of its name: in CONFIG,
# its images' tables, its compilers.mk and its SHA256SUMS, and under
# offsets/, its tables of offsets. config/'s own files are every region's.
# A region config/regions.txt gives a parent takes from it each of those
# tables it has none of its own for, but SHA256SUMS: an image's directory,
# compilers.mk and a table of offsets. CHAIN is the region, then each
# parent up from it. $(call image_dir,IMAGE) is the directory of IMAGE's tables,
# the first of the chain's that there is, and $(call offsets_of,STEM) the
# table of offsets of the body source STEM.c. IMAGE_HOMES is the directory
# of each image the region builds, and SPLITS each one's splits.txt
CONFIG := config/$(REGION)
CHAIN := $(shell $(TOOL_ENV) $(python_cmd) tools/regions.py --chain)
ifneq ($(.SHELLSTATUS),0)
$(error REGION=$(REGION): tools/regions.py --chain failed)
endif
ifneq ($(REGION),$(firstword $(CHAIN)))
$(error REGION=$(REGION): did not match validated region $(firstword $(CHAIN)))
endif
OFFSET_DIR := $(if $(filter $(REGION),$(firstword $(CHAIN))),offsets/$(REGION),$(error REGION=$(REGION): no offset directory))
image_dir = $(firstword $(wildcard $(patsubst %,config/%/$1,$(CHAIN))) $(CONFIG)/$1)
offsets_of = $(firstword $(wildcard $(patsubst %,offsets/%/$1.txt,$(CHAIN))) $(OFFSET_DIR)/$1.txt)
IMAGE_HOMES := $(foreach i,$(sort $(notdir $(patsubst %/splits.txt,%,$(wildcard $(patsubst %,config/%/*/splits.txt,$(CHAIN)))))),$(call \
	image_dir,$i))
SPLITS := $(addsuffix /splits.txt,$(IMAGE_HOMES))
COMPILERS_MK := $(firstword $(wildcard $(patsubst %,config/%/compilers.mk,$(CHAIN))) $(CONFIG)/compilers.mk)
# build/ holds one region's files, and build/region.txt names it. A make
# that writes there for another region stops here, before it reads a table
# or writes a file, under make -n too: make clean first, or build the other
# region in a checkout of its own. REGIONAL is this run's goals that write a
# region's files, each but accept, whose gates do, and clean, format, help,
# review and test
REGIONAL := $(filter-out accept clean format help review test,$(or $(MAKECMDGOALS),all))
HELD := $(strip $(file <build/region.txt))
ifneq ($(and $(or $(REGIONAL),$(filter accept,$(MAKECMDGOALS))),$(HELD),$(filter-out $(HELD),$(REGION))),)
$(error build/ holds $(HELD)'s files, and this make builds $(REGION)'s; run make clean first, or build $(REGION) in another checkout)
endif
# The goals that build, each of which needs the C compiler and sha256sum
BUILDING   := $(filter all check progress relink shift offsets dc dc-disc dc-pictures dc-check dc-stubs dc-order pc,$(or $(MAKECMDGOALS),all))
# The stub pass and the disc build use different initializers for the
# same object. A single run must choose one set of include paths.
ifneq ($(and $(filter dc-stubs,$(MAKECMDGOALS)),$(filter-out dc-stubs,$(MAKECMDGOALS))),)
$(error make dc-stubs takes no other goal)
endif
# The goals that build with GCC
DC_GOALS   := $(filter dc dc-disc dc-pictures dc-check dc-stubs dc-order build/dc/%,$(MAKECMDGOALS))
# The goals for which make reads dc.mk, make dc's rules: DC_GOALS, and a
# file under tools/sh-elf/ or tools/sh4zam/, which dc.mk alone builds or
# fetches. A fault in dc.mk stops only a run that names one of these goals
DC_MK_GOALS := $(strip $(DC_GOALS) $(filter tools/sh-elf/% tools/sh4zam/%,$(MAKECMDGOALS)))
# The goals for which make reads engine/engine.mk, the engine's rules:
# native, play, a goal named engine-*, engine-test among them, or a
# file under build/engine/, none of which writes build/gen/. No other goal
# reads a make file under engine/, but pc, which writes build/gen/ first, as
# DC_GOALS do
ENGINE_GOALS := $(filter native play engine-% build/engine/%,$(MAKECMDGOALS))
# The PC and native engine ports are of Japan's game: their goals stop for
# another region. Dreamcast GCC builds (DC_GOALS) support Japan, US and Europe
ENGINE_PORT_GOALS := $(strip $(ENGINE_GOALS) $(filter pc,$(MAKECMDGOALS)))
ifneq ($(and $(ENGINE_PORT_GOALS),$(filter-out jp,$(REGION))),)
$(error make $(firstword $(ENGINE_PORT_GOALS)): the ports build Japan's game, and REGION is $(REGION))
endif
# Whole-image relink and shift proofs (and config/jp/kept.txt's fixed-address
# exceptions) are verified for Japan's disc alone; regional relink/shift are
# deferred pending retail whole-link verification
RELINK_GOALS := $(filter relink shift build/relink/%,$(MAKECMDGOALS))
ifneq ($(and $(RELINK_GOALS),$(filter-out jp,$(REGION))),)
$(error make $(firstword $(RELINK_GOALS)): relink and shift are verified for Japan's game (REGION=jp) alone, and REGION is $(REGION))
endif
# make accept, clean, format, help, lint, review and test compile no object,
# so they skip tools/deps.py and the objects' .d files, and refresh no tool's
# stamp
COMPILING  := $(filter-out accept clean format help lint review test $(ENGINE_GOALS),$(or $(MAKECMDGOALS),all))
# The goals of COMPILING that may write build/gen/ from the disc: those that
# build the images, the matching build's or GCC's, and a file under build/.
# For these alone make keeps the records of the commands that write it
FROM_DISC  := $(filter all relink shift dc dc-disc dc-pictures dc-order pc build/%,$(COMPILING))
# Only goals that can run SHC refresh wibo and compiler stamps. The
# host check for those builds also requires timeout and the tools that
# fetch any missing releases.
SHC_GOALS  := $(if $(RUNS_SHC),$(filter-out dc dc-disc dc-pictures dc-check dc-stubs dc-order pc build/dc/%,$(COMPILING)))

include $(COMPILERS_MK)
# A source of GAME_ASMCODE_C's takes that route alone, whatever ASMCODE finds
ASMCODE := $(filter-out $(GAME_ASMCODE_C),$(ASMCODE))

# The directories that hold the sources, as tools/images.py's ROOTS names them
ROOTS := src sdk modules events loader
# The tree holds every region's sources, and a build takes those its own
# region's tables place. $(call placed,TABLES) is each source a row of one
# of TABLES places, each a splits.txt. ELSEWHERE is each source that another
# region's tables place and this one's don't, and $(call here,SOURCES) is
# SOURCES without them: what the build compiles, scans for bodies and
# checks. A source no region places belongs to them all
placed = $(sort $(shell awk '{ sub(/#.*/, "") } NF >= 4 && $$1 ~ "/" { print $$1 }' /dev/null $1))
ELSEWHERE := $(filter-out $(call placed,$(SPLITS)),$(call placed,$(filter-out $(SPLITS),$(wildcard \
	config/*/*/splits.txt))))
here = $(filter-out $(ELSEWHERE),$1)
# SHC's releases, as the settings that name them. Reject contradictory
# per-release source lists before filtering to the active region, then derive
# USED_RELEASES from the region's active routes so host checks require only
# the SHC releases this region actually uses (plus R32 for asmsh/lnk/cnvs)
RELEASES := R10 R26 R32 V51R03
$(foreach r,GAME SDK RUNTIME,$(if $(and $(filter 1,$(words $($r_RELEASE))),$(filter $(RELEASES),$($r_RELEASE))),,$(error $(COMPILERS_MK): \
	$r_RELEASE names the release of a route, one of $(RELEASES))))
RELEASE_CONFLICTS := $(sort $(foreach r,$(RELEASES),$(filter $($r_C),$(foreach o,$(filter-out $r,$(RELEASES)),$($o_C)))))
ifneq ($(RELEASE_CONFLICTS),)
$(error $(COMPILERS_MK): $(RELEASE_CONFLICTS): listed in more than one release ($(RELEASES)))
endif
# compilers.mk finds these lists by searching the tree, which holds every
# region's sources: each keeps the build's
$(foreach l,INLINE_C ASMCODE KAMUI_C RUNTIME_C MOVIE_SDK LOADER_SDK LOADER_C $(foreach r,$(RELEASES),$r_C),$(eval $l := $$(call here,$$($l))))
USED_RELEASES := $(sort R32 $(GAME_RELEASE) $(SDK_RELEASE) $(RUNTIME_RELEASE) $(foreach r,$(RELEASES),$(if $($r_C),$r)))

# The tools make downloads where the host runs SHC: wibo and the SHC releases
# this region's routes use, each that no setting names elsewhere
PINNED     := $(if $(RUNS_SHC),$(filter tools/%,$(WIBO) $(foreach r,$(USED_RELEASES),$($r)/shc.exe)))
LLVM       := tools/llvm/bin
CLANG_TOOLS := $(LLVM)/clang-format $(LLVM)/clang-tidy
# clang-format's output and clang-tidy's checks change between releases, so
# both are pinned: to these wheels, one release's builds for the host, and
# to the lines tools/SHA256SUMS gives them, which an install writes to
# INSTALLED once both tools are in place. Unless both tools are there and
# INSTALLED holds those lines, make installs the wheels before it runs
# either tool
CLANG_FORMAT_WHEEL := tools/llvm/clang_format-22.1.8-py2.py3-none-$(WHEEL).whl
CLANG_TIDY_WHEEL   := tools/llvm/clang_tidy-22.1.8-py2.py3-none-$(WHEEL).whl
wheel_sums = awk '$$2 == "$(CLANG_FORMAT_WHEEL)" || $$2 == "$(CLANG_TIDY_WHEEL)"' tools/SHA256SUMS
INSTALLED  := tools/llvm/wheels.txt
ifneq ($(wildcard $(CLANG_TOOLS) $(INSTALLED)) $(strip $(file <$(INSTALLED))),$(CLANG_TOOLS) $(INSTALLED) $(strip $(shell $(wheel_sums))))
UNINSTALLED := $(CLANG_TOOLS)
endif
DOWNLOADS  := $(filter-out $(wildcard $(PINNED)),$(if $(filter $(BUILDING),$(SHC_GOALS)),$(PINNED)) \
	$(if $(filter lint format,$(MAKECMDGOALS)),$(UNINSTALLED)))
# The downloads that unpack with tar, as patterns: SHC's releases, which
# gzip compressed, and the toolchain, which dc.mk adds
UNPACKED   := %/shc.exe
# tar unpacks a compressed archive through the format's library where it was
# built with one, as libarchive's tar is with zlib and liblzma, and through
# the format's program where it wasn't, as GNU tar runs gzip and xz.
# tar --version names each library tar was built with, as zlib/1.2.12.
# $(call unpacker,LIBRARY,PROGRAM) is PROGRAM where it names no LIBRARY, so
# where this host's tar runs PROGRAM to unpack that format
unpacker = $(if $(findstring $1,$(shell tar --version 2> /dev/null)),,$2)
# $(call lacking,COMMANDS) is each command the run needs that the host
# lacks, in this order: the C compiler, for a build or make lint;
# sha256sum, for a build or a download; timeout, which runs wibo, for a
# build that runs SHC; curl, for a download; tar, for a download in
# UNPACKED, and gzip where tar runs it; then COMMANDS; then cmp, unless
# COMMANDS names it, for a goal of the matching build, which compares each
# table of offsets with the one its source's stub build gives. make -n needs
# none.
# Installing clang-format and clang-tidy runs python3 -m venv, which needs
# Python's ensurepip; Debian and Ubuntu ship it apart, in python3-venv. A
# list piped to sha256sum -c is named -, since macOS's own sha256sum reads
# no list from its standard input otherwise
lacking = $(shell for c in $(if $(DRY_RUN),,$(if $(BUILDING)$(filter lint,$(MAKECMDGOALS)),$(firstword $(CC))) \
	$(if $(BUILDING)$(DOWNLOADS),sha256sum) $(if $(filter $(BUILDING),$(SHC_GOALS)),timeout) $(if $(DOWNLOADS),curl) \
	$(if $(filter $(UNPACKED),$(DOWNLOADS)),tar $(call unpacker,zlib,gzip)) $1 \
	$(if $(filter cmp,$1),,$(if $(filter $(MATCHING_GOALS),$(BUILDING)),cmp))); do \
	command -v $$c > /dev/null || echo $$c; done; $(if $(DRY_RUN),,$(if $(filter $(CLANG_TOOLS),$(DOWNLOADS)), \
	$(python) -c 'import ensurepip' 2> /dev/null || echo python3-venv)))
# $(call check_host,COMMANDS) stops make, naming each command
# $(call lacking,COMMANDS) gives
check_host = $(if $(call lacking,$1),$(error $(call lacking,$1): not found; see README.md#build))
# Where make reads dc.mk, dc.mk checks the host, once it adds GCC's
# downloads and commands
ifeq ($(DC_MK_GOALS),)
$(call check_host)
endif

# Inline assembly in a module, an event or the loader needs its release and
# flags shown by a byte match and given by a rule here; stop rather than
# choose one
UNSETTLED := $(call here,$(filter-out $(MOVIE_SDK),$(call inline_asm,modules events loader)))
ifneq ($(UNSETTLED),)
$(error $(UNSETTLED): no rule gives this inline assembly its release and flags; see TOOLCHAIN.md#c-for-shc)
endif
# A route is how a C source builds: the headers it sees, its flags, and
# whether SHC writes its object or assembly for asmsh. The game's C, the
# loader's own and Kamui's take the game's route; the SDK's C, the movie's
# SDK members and the loader's the SDK's; and the C runtime, GD_C, R26_C, the
# patched and grafted sources and those with inline assembly one of their
# own. GAME_ASMCODE_C names the game's C with inline assembly that takes the
# game's route through assembly, where ASMCODE's takes the SDK's flags
GAME_OBJ := $(patsubst %.c,build/%.obj,$(filter-out $(ASMCODE) $(GAME_ASMCODE_C) $(PATCHED_C) $(MOVIE_SDK) $(LOADER_SDK) \
	$(NONMATCHING_C),$(call here,$(shell find src modules events -name '*.c'))) $(LOADER_C) $(KAMUI_C))
GAME_ASMCODE_OBJ := $(patsubst %.c,build/%.obj,$(GAME_ASMCODE_C))
SDK_OBJ  := $(patsubst %.c,build/%.obj,$(filter-out $(PATCHED_C) $(GRAFTED_C) $(DONOR_C) $(R26_C) $(GD_C) $(ASMCODE) $(RUNTIME_C) $(KAMUI_C),$(call here,$(shell find sdk -name '*.c')) $(MOVIE_SDK) $(LOADER_SDK)))
RUNTIME_OBJ := $(patsubst %.c,build/%.obj,$(RUNTIME_C))
PATCHED_OBJ := $(patsubst %.c,build/%.obj,$(PATCHED_C))
GRAFTED_OBJ := $(patsubst %.c,build/%.obj,$(GRAFTED_C))
R26_SDK_OBJ := $(patsubst %.c,build/%.obj,$(R26_C))
GD_OBJ   := $(patsubst %.c,build/%.obj,$(GD_C))
ASMCODE_OBJ := $(patsubst %.c,build/%.obj,$(ASMCODE))
# The objects of the tree's C sources, one class for each route
C_SOURCE_OBJ := $(GAME_OBJ) $(GAME_ASMCODE_OBJ) $(SDK_OBJ) $(RUNTIME_OBJ) $(PATCHED_OBJ) $(GRAFTED_OBJ) $(R26_SDK_OBJ) \
	$(GD_OBJ) $(ASMCODE_OBJ)
ASM_SRC  := $(call here,$(shell find $(ROOTS) -name '*.src'))
ASM_OBJ  := $(patsubst %.src,build/%.obj,$(ASM_SRC))
# Stop on a C source and an assembly source of one stem: every image links
# build/<stem>.obj, which make would build by whichever rule it reads last
OBJECT_CONFLICTS := $(filter $(ASM_OBJ),$(C_SOURCE_OBJ))
ifneq ($(OBJECT_CONFLICTS),)
$(error $(OBJECT_CONFLICTS:build/%.obj=%) has a .c and a .src, which would build one object)
endif
# $(call from_tools,ITEMS) gives each item of ITEMS, a Python iterable in
# which bodies, images and tables name tools/bodies.py, tools/images.py and
# tools/tables.py, and stops make where the query fails. A comma outside
# parentheses in ITEMS would end make's argument, and a single quote the
# shell's word
from_tools = $(shell $(TOOL_ENV) $(python_cmd) -c 'import sys; sys.path[:0] = ["tools"]; import bodies, images, tables; print(*$1)')$(if $(filter-out 0,$(.SHELLSTATUS)),$(error $1 failed))
# The gen/ ranges the tables place, whose C the build writes from the disc,
# and the images that place them
GEN      := $(sort $(call from_tools,(row[0] for path in "$(SPLITS)".split() \
	for row in tables.table(path) if row[0].startswith("gen/"))))
GEN_OBJ  := $(GEN:%.c=build/%.obj)
GEN_CONF := $(sort $(foreach f,$(GEN),$(word 2,$(subst /, ,$f))))

# The source groups that give make V=1's and make progress's reports each
# source's route
ROUTES := --patched $(PATCHED_C) --grafted $(GRAFTED_C) --inline $(INLINE_C)

# One link for each source in each image whose splits.txt places it, at that
# image's addresses. image, object and stub_object take a link's stem,
# <image>/<source less its extension>
LINKS    := $(sort $(shell awk '{ sub(/#.*/, "") } NF >= 4 && $$1 ~ "/" { \
	split(FILENAME, conf, "/"); sub(/\.[a-z]+$$/, ".bin", $$1); print "build/" conf[3] "/" $$1 }' /dev/null $(SPLITS)))
image    = $(firstword $(subst /, ,$1))
object   = build/$(patsubst $(call image,$1)/%,%,$1).obj
stub_object = build/stub/$(patsubst $(call image,$1)/%,%,$1).obj
GEN_LINKS := $(foreach f,$(GEN),$(filter build/%/$(f:.c=.bin),$(LINKS)))
# Stop on a source no region's splits.txt places: no goal would build it
UNPLACED := $(filter-out $(foreach l,$(LINKS),$(call object,$(l:build/%.bin=%))),$(C_SOURCE_OBJ) $(ASM_OBJ))
ifneq ($(UNPLACED),)
$(error $(UNPLACED:build/%.obj=%) has no row in any splits.txt)
endif

# The original files the build reads: each binary's, which make rebuilds
# under build/, along with the .BIN each .PRS decodes to; each event that
# repeats another byte for byte, which make checks but never rebuilds; and
# each motion file's, which make checks, and make dc decodes to
# build/gen/img/ for its content and 1ST_READ.BIN's census
# (TOOLCHAIN.md#motion-files)
IMAGE_META := $(call from_tools,images.make_meta())
DISC_DIR := $(patsubst dir:%,%,$(filter dir:%,$(IMAGE_META)))
DISC     := $(patsubst disc:%,%,$(filter disc:%,$(IMAGE_META)))
ALIASES  := $(patsubst alias:%,%,$(filter alias:%,$(IMAGE_META)))
MOTIONS  := $(patsubst motion:%,%,$(filter motion:%,$(IMAGE_META)))
ORIG     := $(addprefix orig/,$(DISC) $(ALIASES) $(MOTIONS))
DECODED  := $(addprefix build/,$(patsubst %.PRS,%.BIN,$(filter %.PRS,$(DISC))))
IMAGES   := $(addprefix build/,$(DISC)) $(DECODED)
# GDI_IMAGE is each .gdi file at orig/'s top: make extracts the files orig/
# lacks from the one there, and make dc-disc builds its disc from it. FOUND
# counts the words that open with orig/: a name can hold spaces, but no slash
GDI_IMAGE := $(shell [ ! -d orig ] || find orig -maxdepth 1 -iname '*.gdi')
FOUND    := $(words $(filter orig/%,$(GDI_IMAGE)))

# The sources that include bodies of data from the disc (.inc files written
# under build/gen/), and their stub includes under build/stub/. tools/bodies.py
# reads each source as the build's region compiles it, skipping sources placed
# only by other regions.
BODY_SCAN := $(call from_tools,bodies.scan_make(images.ROOTS, images.elsewhere()))
BODY_C   := $(filter %.c,$(BODY_SCAN))
STUB_INC_FILES := $(filter build/stub/%,$(BODY_SCAN))
# A text.inc stub is not zeros: tools/data.py --texts writes a distinct
# placeholder for each of its source's strings, at the string's declared length
TEXTS    := $(filter %/text.inc,$(STUB_INC_FILES))
# A values.inc stub defines each VALUE_n its source writes, as 0: tools/data.py
# --values reads them from the source
VALUES   := $(filter %/values.inc,$(STUB_INC_FILES))
ZERO_INC_FILES := $(filter-out $(TEXTS) $(VALUES),$(STUB_INC_FILES))
STUB_OBJ := $(BODY_C:%.c=build/stub/%.obj)
SDK_STUB_OBJ := $(filter $(SDK_OBJ:build/%=build/stub/%),$(STUB_OBJ))
PATCHED_STUB_OBJ := $(filter $(PATCHED_OBJ:build/%=build/stub/%),$(STUB_OBJ))
GAME_ASMCODE_STUB_OBJ := $(filter $(GAME_ASMCODE_OBJ:build/%=build/stub/%),$(STUB_OBJ))
GD_STUB_OBJ := $(filter $(GD_OBJ:build/%=build/stub/%),$(STUB_OBJ))
# SDK_ASMCODE_C names the SDK's C with inline assembly that sees the SDK's
# headers and its bodies, where ASMCODE's other sources see ASMCODE_INC's
SDK_ASMCODE_STUB_OBJ := $(filter $(SDK_ASMCODE_C:%.c=build/stub/%.obj),$(STUB_OBJ))
# The stubs of the game's route: each that takes no other
GAME_STUB_OBJ := $(filter-out $(SDK_STUB_OBJ) $(PATCHED_STUB_OBJ) $(GAME_ASMCODE_STUB_OBJ) $(GD_STUB_OBJ) \
	$(SDK_ASMCODE_STUB_OBJ),$(STUB_OBJ))
# Stop on a body source whose route has no stub rule: the game's, its route
# through assembly, the SDK's, GD_C's, SDK_ASMCODE_C's and the patched routes
# have one, and on any other its stub would build as game code. Stop too on
# one in the loader's own code or a patched source in src/, for which the
# game's and the patched stub rules search other headers than its route does
UNSTUBBED := $(filter $(R26_C) $(RUNTIME_C) events/shared/sdk/% $(GRAFTED_C) \
	$(filter-out $(SDK_ASMCODE_C),$(ASMCODE)) $(LOADER_C) $(filter src/%,$(PATCHED_C)),$(BODY_C))
ifneq ($(UNSTUBBED),)
$(error $(UNSTUBBED): no rule builds this body source's stub on its route; see TOOLCHAIN.md#stub-and-full-builds)
endif
# The .inc files tools/data.py --bodies writes from the disc, one for each
# stub include
GEN_INC_FILES := $(STUB_INC_FILES:build/stub/%=build/gen/%)
C_OBJ    := $(C_SOURCE_OBJ) $(STUB_OBJ) $(GEN_OBJ)
BODY_LINKS := $(foreach f,$(BODY_C),$(filter build/%/$(f:.c=.bin),$(LINKS)))
STUB_LINKS := $(BODY_LINKS:build/%=build/stub/%)
# READS is each source's reads, build/reads/<source less .c>.d, for each body
# source and each C source 1ST_READ.BIN's splits.txt places. A source's
# reads name the files it includes, as an object's .d file does. The host's
# C compiler alone writes them, so a host that runs no SHC writes them too
READS    := $(patsubst %.c,build/reads/%.d,$(sort $(BODY_C) $(patsubst build/%.obj,%.c,$(filter $(C_SOURCE_OBJ),\
	$(patsubst build/1st_read/%.bin,build/%.obj,$(LINKS))))))
# OFFSETS is each body source's table of offsets, <source less .c>.txt
# under offsets/$(REGION)/ or a parent's directory there, which records
# where the source's data sits in the original
# (TOOLCHAIN.md#stub-and-full-builds). BUILT_OFFSETS is each
# table as its source's stub build gives it, under build/offsets/. Both are
# in the order of their paths, so make names the tables in one order on
# every host
OFFSETS  := $(foreach s,$(sort $(BODY_C:.c=)),$(call offsets_of,$s))
BUILT_OFFSETS := $(patsubst %.c,build/offsets/%.txt,$(sort $(BODY_C)))

# The links make check builds, without the disc: each source's, or its stub's
# where it has bodies, and no gen/ range's, whose C comes from the disc
CHECKED  := $(filter-out $(BODY_LINKS) $(GEN_LINKS),$(LINKS)) $(STUB_LINKS)
# The files CONFIG's SHA256SUMS records, one line each, and no others: the
# original files, and the build/ files make checks against their own lines,
# the links and the decoded images
EXPECTED := $(ORIG) $(CHECKED) $(BODY_LINKS) $(DECODED)

C_FILES  := $(shell find $(ROOTS) -name '*.[ch]')
TIDIED   := $(patsubst %,build/lint/%.tidy,$(call here,$(filter %.c,$(C_FILES))))
# The tables, and build/tables.txt, their inventory
TABLES   := $(wildcard $(addsuffix /*.txt,$(IMAGE_HOMES))) build/tables.txt

# 1ST_READ.BIN's imports, and the symbols.txt of each image they name,
# which gives each import its address. A tree without imports.txt imports
# nothing
IMPORTS  := $(wildcard $(call image_dir,1st_read)/imports.txt)
IMPORTED := $(sort $(foreach i,$(if $(IMPORTS),$(shell awk '{ sub(/#.*/, "") } NF { print $$2 }' $(IMPORTS))),$(call \
	image_dir,$i)/symbols.txt))
# An image's tables, and 1ST_READ.BIN's symbols, which other images can use.
# For 1ST_READ.BIN they include IMPORTS and IMPORTED too. table_files gives
# the resolved config paths; image_tables adds data.txt where present so the
# per-image record build/tables/$1.txt invalidates only that image when a
# child override is added or removed (even with an older parent timestamp)
table_files = $(call image_dir,$1)/splits.txt $(call image_dir,$1)/symbols.txt $(call image_dir,1st_read)/symbols.txt \
	$(wildcard $(call image_dir,$1)/disc.txt) $(if $(filter 1st_read,$1),$(IMPORTS) $(IMPORTED))
image_tables = $(call table_files,$1) $(wildcard $(call image_dir,$1)/data.txt)
tables = $(call table_files,$1) $(if $(COMPILING),build/tables/$1.txt)
# The image a source reads its bodies from: the first, by name, that links it
home = $(firstword $(patsubst build/%/$(1:.c=.bin),%,$(filter build/%/$(1:.c=.bin),$(LINKS))))
# Each binary's name and its file on the disc, and each motion file's.
# disc_image gives the original image tools/data.py, tools/content.py and
# tools/splice.py read: the file in orig/, or the .BIN build/gen/img/
# decodes its .PRS to
CONFS    := $(join $(addsuffix :,$(shell echo $(basename $(notdir $(DISC))) | tr A-Z a-z)),$(DISC))
MOTION_CONFS := $(join $(addsuffix :,$(shell echo $(basename $(notdir $(MOTIONS))) | tr A-Z a-z)),$(MOTIONS))
disc_image = $(foreach f,$(patsubst $1:%,%,$(filter $1:%,$(CONFS) $(MOTION_CONFS))),$(if $(filter %.PRS,$f),build/gen/img/$(notdir $(f:.PRS=.BIN)),orig/$f))
# The image the splicer builds for each image's name: its file under build/,
# or for a .PRS file the .BIN it decodes to
spliced = $(foreach f,$(patsubst $1:%,%,$(filter $1:%,$(CONFS))),build/$(f:.PRS=.BIN))
# Each image linked whole, which make relink compares with its splice
RELINKED := $(foreach c,$(CONFS),build/relink/$(firstword $(subst :, ,$c)).bin)
# Each image's candidate fixed addresses, which make shift lists
FIXED    := $(RELINKED:.bin=/fixed.txt)
# An original file's check, which each step reading it waits for
verified = $(patsubst orig/%,build/verified/%.ok,$(filter orig/%,$1))

# A tool's stamp holds the hashes of its files, so replacing one, or
# pointing at another copy, rebuilds what it built. SHC runs under wibo, so a
# release's stamps include wibo's; asmsh, lnk and cnvs are R32's, so what they
# build depends on R32's stamp
WIBO_ID := build/tools/wibo.id
R10_ID  := build/tools/r10.id $(WIBO_ID)
R26_ID  := build/tools/r26.id $(WIBO_ID)
R32_ID  := build/tools/r32.id $(WIBO_ID)
V51R03_ID := build/tools/v51r03.id $(WIBO_ID)
# $(call release,SOURCE,ROUTE) is the setting that names the release building
# SOURCE on ROUTE, one of GAME, SDK and RUNTIME, and $(call label,RELEASE)
# the release's name in a status line
SHC_IDS := $(sort $(foreach r,$(USED_RELEASES),$($r_ID)))
ALL_SHC_IDS := $(sort $(foreach r,$(RELEASES),$($r_ID)))
release = $(or $(firstword $(foreach r,$(RELEASES),$(if $(filter $1,$($r_C)),$r))),$($2_RELEASE))
label = $(subst V,v,$(subst R,r,$1))
# In a recipe, the setting that names the release of the rule's source on
# the game's, SDK's and runtime's routes
game_release = $(call release,$<,GAME)
sdk_release = $(call release,$<,SDK)
runtime_release = $(call release,$<,RUNTIME)
# $(call stamps,OBJECTS,ROUTE) has each of OBJECTS, the object of a C source
# or its stub's, wait for the stamp of the release that builds the source on
# ROUTE, and for no other's
source_of = $(patsubst build/%.obj,%.c,$(patsubst build/stub/%,build/%,$1))
stamps = $(foreach r,$(RELEASES),$(foreach o,$(strip $(foreach o,$1,$(if $(filter $r,$(call release,$(call \
	source_of,$o),$2)),$o))),$(eval $o: $($r_ID))))

# The files of the matching build: each object SHC or asmsh writes, each
# source's link, each image, its whole link and its shift's list, each
# table of offsets a stub build gives and its check, the stamps of wibo and
# SHC, and any wibo or file of an SHC release under tools/. A host that runs
# no SHC refuses one named as a goal, as it does a goal of MATCHING_GOALS
MATCHING_FILES := $(C_OBJ) $(ASM_OBJ) $(LINKS) $(STUB_LINKS) $(IMAGES) $(RELINKED) $(FIXED) build/relink/fixed.txt \
	$(BUILT_OFFSETS) $(BUILT_OFFSETS:.txt=.ok) $(ALL_SHC_IDS) tools/wibo-% tools/shc-%
$(call refuse_matching,$(MATCHING_FILES))

# $(call refresh,NAME,FILES) writes sha256sum's lines for FILES, each a hash
# and a path, to NAME's stamp unless it holds them already, so an unchanged
# tool in the same place rebuilds nothing. A glob in FILES sorts in the C
# locale, so a change of locale leaves a stamp alone
refresh = LC_ALL=C; export LC_ALL; mkdir -p build/tools && id="$$(sha256sum $2)" && \
	{ [ "$$(cat build/tools/$1.id 2>/dev/null)" = "$$id" ] || echo "$$id" > build/tools/$1.id; }
# A line break, as text
define newline


endef
# $(call differs,A,B) is nonempty where the texts A and B differ
differs = $(subst x$1,,x$2)$(subst x$2,,x$1)
# $(call unheld,FILE,TEXT) is nonempty unless FILE holds TEXT as $(file >)
# writes it, TEXT and a line break. make 4.4 reads the file back without the
# break. make 4.3 finds the break by a pointer into its buffer from before
# the read grew the buffer, and keeps it where the grown buffer lies lower
# in memory, as for some long files (Savannah #58497). So FILE holds TEXT
# where it reads as TEXT with the break or without it. A missing FILE holds
# no text
unheld = $(call unheld_text,$(file <$1),$2)
unheld_text = $(and $(call differs,$1,$2),$(call differs,$1,$2$(newline)))
# $(call record,FILE,TEXT) writes TEXT to FILE as make reads the makefiles,
# unless FILE holds it already, so FILE is as new as TEXT's last change. A
# new FILE is dated the epoch, 1970's first minute in UTC: it records TEXT
# from then on, and its first write rebuilds nothing. East of UTC, that
# minute in local time falls before the epoch, and make takes such a date
# for one far in the future. An inventory is a record of paths, sorted,
# which a rule that lists the paths lists too: the paths track their edits,
# and the inventory their membership, a deletion among them
record = $(if $(wildcard $1),$(if $(call unheld,$1,$2),$(file >$1,$2)), \
	$(shell mkdir -p $(dir $1))$(file >$1,$2)$(shell TZ=UTC0 touch -t 197001010000 $1))
# $(call keep,FILE,TEXT) writes TEXT to FILE unless FILE holds it already. A
# FILE it writes for the first time is dated as written
keep = $(if $(call unheld,$1,$2),$(file >$1,$2))
# $(call recorded,SOURCE,RECIPE) is $@.cmd, the record of $@'s command, for a
# rule to name among $@'s prerequisites under .SECONDEXPANSION. RECIPE names
# the variable that $@'s recipe runs, and the record holds its text as make
# expands it for $@: with $@'s own variables, as config/gcc.mk gives an
# object its flags, with SOURCE as $<, which names no prerequisite while make
# works out the prerequisites, with Q as @, whatever V makes it, and with
# python_cmd as python3, whatever PYTHON makes it. make
# keeps the text in the record as it works out $@'s prerequisites, under
# make -n too, so $@ builds again where its command changes, and on no edit
# to a makefile that leaves the command as it was, as a comment does. A
# target with no record builds again: nothing says what command built it.
# $@'s directory must be in place
recorded = $(foreach <,$(firstword $1 $@),$(foreach Q,@,$(foreach python_cmd,python3,$(call keep,$@.cmd,$($2)))))$@.cmd
# $(call adopted,SOURCE,RECIPE) is recorded's record of $@'s command, for a
# target that a tree may hold from before its record. A record it writes
# beside a $@ in place is dated the epoch, as record dates a new file: $@ is
# taken for built by the command, and the record's first write builds
# nothing again. Where the record is missing, it makes $@'s directory first
adopted = $(if $(wildcard $@.cmd),$(call recorded,$1,$2),$(if $(wildcard $(@D)),,$(shell mkdir -p $(@D)))$(call \
	recorded,$1,$2)$(if $(wildcard $@),$(shell TZ=UTC0 touch -t 197001010000 $@.cmd)))
# $(call disc_recorded,SOURCE,RECIPE) is adopted's record for a step that
# writes build/gen/ from the disc, and names none for a goal outside
# FROM_DISC, which runs no such step. make 4.3 works out every target's
# prerequisites as it starts, whatever the goal, so without FROM_DISC make
# check and make dc-check would keep the bodies' and the contents' records
disc_recorded = $(if $(FROM_DISC),$(call adopted,$1,$2))
# $(call stamp,NAME,TOOL,FILES,GOALS) makes NAME's stamp of TOOL from its
# FILES. GOALS are this run's goals that may use TOOL, and for none make leaves
# the stamp alone. For any, make refreshes it as it reads the makefiles,
# so make -n shows what a changed tool rebuilds, and a refresh that fails
# stops make. So does a missing TOOL, unless make fetches or builds it
# under tools/: then make refreshes the stamp once TOOL is in place, and
# what depends on the stamp builds again in the same run if it changed
define stamp
build/tools/$1.id: | $(filter tools/%,$2)
	$$(Q)$$(call refresh,$1,$3)
ifneq ($4,)
ifneq ($$(wildcard $2),)
$$(shell $$(call refresh,$1,$3))
ifneq ($$(.SHELLSTATUS),0)
$$(error build/tools/$1.id: can't refresh it from $3)
endif
else ifneq ($(filter tools/%,$2),)
build/tools/$1.id: FORCE
else
$$(error $2: no such file)
endif
endif
endef

comma := ,
space := $(empty) $(empty)
# Print a step's status line: its label, $1, padded to the longest label's
# six characters, then $2 as given. tools/splice.py prints its line in this
# column too
status = printf '  %-6s %s\n' '$1' $(call quoted,$2)
# SHC under wibo now and then deadlocks. A tool still running after HUNG
# seconds is taken for hung: timeout sends TERM to it and what it started,
# and KILL to the tool if it still runs GRACE seconds on. wibo ends on TERM,
# as does the wibo SHC starts for each pass, so none outlives the timeout
# and make can be run again. HUNG and GRACE are variables so that a test
# can shorten them; tools/link.py keeps its own
HUNG  := 600
GRACE := 10
export HUNG GRACE
# CI and accept retry only a tool whose supervisor actually timed out. Their
# wrapper writes the final attempt to the same log quiet inspects on an
# ordinary run
ifeq ($(RETRY_WIBO_TIMEOUT),1)
wibo = sh tools/retry_wibo.sh $@.log $(call quoted,$(ADMITTED)) $(WIBO)
else
wibo = timeout --verbose -k $(GRACE) $(HUNG) $(WIBO)
endif
# asmsh interprets '/' as an option prefix
dos = '$(subst /,\,$1)'
# Keep SHC's or asmsh's output in $@.log, and print it and fail on a nonzero
# status or on any error or warning it reports, since some warnings come with
# status 0. A log that awk can't read fails too. ADMITTED, set for a source in
# compilers.mk, is the text of one warning its compile may report once
quiet = $(if $(filter 1,$(RETRY_WIBO_TIMEOUT)),,> $@.log 2>&1) && awk -v admitted='$(ADMITTED)' '/ \([EWF]\) / { if (admitted != "" && index($$0, admitted) && !seen++) next; exit 1 }' $@.log || (cat $@.log; false)
# R10 names its temporary files from its process id's digits, so two
# compiles sharing SHC_TMP can clash; each object takes a directory of its own
shc_tmp = $(@:build/%.obj=build/tmp/%)
# $(call shc,RELEASE,INCLUDES,SOURCE,OPTIONS) runs RELEASE's shc.exe on
# SOURCE with OPTIONS, searching INCLUDES, directories split by commas, for
# headers. SHC's parameters hold 256 characters, which the longest of these
# command lines nears, and SHCFLAGS' -define, the switch and the build's
# region with each region's macro, would overflow them. So the command line
# takes the option from a response file of that one option, DEFINES_SUB,
# which make writes as it reads the makefiles. SHC reads no response file
# from inside another, so a stub's own, which holds all its options, holds
# the option itself
DEFINES_SUB := build/defines.sub
shc = mkdir -p $(shc_tmp) && SHC_LIB=$1 SHC_TMP=$(shc_tmp) SHC_INC=$2 $(wibo) $1/shc.exe $3 $(patsubst \
	-define=%,-sub=$(DEFINES_SUB),$4) $(quiet)
# $(call asmsh,SOURCE,OPTIONS) runs R32's asmsh on SOURCE with OPTIONS,
# writing $@ and its listing, $(@:.obj=.lis). Only SOURCE, $@ and its listing
# go through dos, so a path in OPTIONS takes its own $(call dos,...)
asmsh = $(wibo) $(R32)/asmsh.exe $(call dos,$1) -object=$(call dos,$@) -list=$(call dos,$(@:.obj=.lis)) $2 $(quiet)

GAME_INC    := sdk/include,src,modules,events,build/gen/src,build/gen/modules,build/gen/events,build/gen/sdk
STUB_INC    := sdk/include,src,modules,events,build/stub/src,build/stub/modules,build/stub/events,build/stub/sdk
# A gen/ range's C, and make dc's content, include ninja.h and the headers
# of the types their rows give
GEN_INC     := sdk/include,src,modules
SDK_INC     := sdk/include,sdk,modules,.,build/gen/sdk,build/gen/modules,build/gen/loader
SDK_STUB_INC := sdk/include,sdk,modules,.,build/stub/sdk,build/stub/modules,build/stub/loader
R26_SDK_INC := sdk/include
# The C runtime's members and GD_C see the SDK's headers alone
RUNTIME_INC := sdk/include,sdk
# GD_C's, and its stubs', which search their bodies last
GD_INC := $(RUNTIME_INC),build/gen/sdk
GD_STUB_INC := $(RUNTIME_INC),build/stub/sdk
ASMCODE_INC := sdk/include,src
# A movie SDK member with inline assembly sees the SDK's headers, as the
# movie's other members do, and its reads search them too. So does each of
# SDK_ASMCODE_C
$(filter $(MOVIE_SDK:%.c=build/%.obj) $(SDK_ASMCODE_C:%.c=build/%.obj),$(ASMCODE_OBJ)) $(SDK_ASMCODE_STUB_OBJ) \
	$(patsubst %.c,build/reads/%.d,$(filter $(MOVIE_SDK) $(SDK_ASMCODE_C),$(ASMCODE))): ASMCODE_INC := $(SDK_INC)
# A patched source sees the SDK's headers, but one in src/ the game's, as a
# source there with inline assembly does
PATCHED_INC = $(if $(filter src/%,$<),$(ASMCODE_INC),$(SDK_INC))
# The suffix of the text asmsh assembles for a patched object: shckit's
# _patched, or _aligned where compilers.mk gives the object an ALIGN,
# a section and an alignment, which tools/align.py declares for the section
# in a copy of shckit's text. A POOLS beside it has tools/align.py put each
# of the section's literal pools on the alignment too, with --pools
assembled = $(if $(ALIGN),_aligned,_patched)
# Only the recipe of a patched source's object, not its stub's, runs
# tools/align.py, so any other object fails where compilers.mk gives
# it an ALIGN or a POOLS, which its recipe would ignore. Its rule's secondary
# expansion, below, sees the object's ALIGN and POOLS
unaligned = $(if $(ALIGN),$(error $@: its recipe runs no tools/align.py, so it takes no ALIGN))$(if \
	$(POOLS),$(error $@: its recipe runs no tools/align.py, so it takes no POOLS))
# Write an object's header dependencies to its .d file. The host compiler's
# preprocessor searches the same directories SHC does, in the same order,
# and defines the macros SHCFLAGS' -define does. A target that is no
# object, as a source's reads are, is its own .d file
shc_defines = $(addprefix -D,$(subst $(comma), ,$(patsubst -define=%,%,$(filter -define=%,$(SHCFLAGS)))))
depend = $(CC) -MM -MP -nostdinc $(shc_defines) $(addprefix -I,$(subst $(comma), ,$1)) -MT $@ \
	-MF $(@:.obj=.d).tmp $< && mv $(@:.obj=.d).tmp $(@:.obj=.d)
# A grafted object's dependencies on its donor's headers go to a .d file of
# their own
depend_donor = $(CC) -MM -MP -nostdinc $(shc_defines) $(addprefix -I,$(subst $(comma), ,$1)) -MT $@ \
	-MF $(@:.obj=_donor.d).tmp $(DONOR_C) && mv $(@:.obj=_donor.d).tmp $(@:.obj=_donor.d)

# Download $1 to $2 only if one line of tools/SHA256SUMS names $2 itself,
# and move it into place only once its hash matches that line's
fetch = sum=$$(awk '$$2 == "$2" { n++; sum = $$1 } END { if (n == 1) print sum }' tools/SHA256SUMS) && \
	{ [ -n "$$sum" ] || { echo '$2: tools/SHA256SUMS gives it no line, or more than one'; false; }; } && \
	curl -fsSL -o $2.part $1 && echo "$$sum  $2.part" | sha256sum -c --quiet - && \
	mv $2.part $2

# sha256sum -c reads the events that repeat another, which no other rule
# asks for. It checks each file make rebuilds from an original against the
# original's line
## build every binary and check each against SHA256SUMS
all: $(IMAGES) $(STUB_LINKS) $(addprefix orig/,$(ALIASES))
	$(file >build/expected.txt,$(EXPECTED))
	$(Q)$(python_cmd) tools/sums.py build/expected.txt build/sums.txt
	$(Q)sha256sum -c --quiet build/sums.txt
	@$(call status,sums,$(words $(EXPECTED) $(DISC)) files match $(CONFIG)/SHA256SUMS)

## link each binary whole, and compare it with its splice
relink: $(RELINKED)

## link each binary at two shifted bases, and check its words
shift: build/relink/fixed.txt

# make dc's link binds each of 1ST_READ.BIN's imports by name, where this
# build links it at an address. tools/imports.py --definitions holds each to
# the definition at that address, in the object of the source placed there,
# or in its stub's where the source has bodies. Those are the objects of
# CHECKED's links, which SHC and asmsh write, so this half of the import
# check runs here, and make dc runs the other, which reads no object. make
# check holds each table of offsets to the one its source's stub build gives
# too, by the table's .ok, and stops on a table that is no body source's
## check disc-free linked sources and README.md's numbers
check: $(CHECKED) $(BUILT_OFFSETS:.txt=.ok)
	$(if $(orphaned),$(error $(orphaned): a table of offsets with no body source. make offsets removes it on x86 Linux; a renamed source takes a git mv; see TOOLCHAIN.md#stub-and-full-builds))
	$(file >build/expected.txt,$(EXPECTED))
	$(Q)$(python_cmd) tools/sums.py build/expected.txt
	$(Q)$(python_cmd) tools/splice.py --check
	$(Q)$(python_cmd) tools/imports.py --definitions
	$(file >build/checked.txt,$(CHECKED))
	$(Q)awk 'NR == FNR { for (i = 1; i <= NF; i++) checked[$$i] = 1; next } $$2 in checked' build/checked.txt $(CONFIG)/SHA256SUMS | sha256sum -c --quiet -
	@$(call status,sums,$(words $(CHECKED)) files match $(CONFIG)/SHA256SUMS)
	$(Q)$(python_cmd) tools/progress.py --check $(ROUTES)

# No rule writes a table under offsets/, which git tracks. make offsets
# copies in each table a stub build gives that differs from the one there,
# or that has none there, and removes each table there that is no body
# source's. It names each table it copies or removes
## write each body source's table of offsets, in offsets/
offsets: $(BUILT_OFFSETS)
	$(if $(filter $(REGION),$(firstword $(CHAIN))),,$(error offsets: invalid REGION=$(REGION)))
	$(Q)for t in $(OFFSETS); do s=$${t#offsets/*/}; cmp -s build/offsets/$$s $$t || { t=$(OFFSET_DIR)/$$s && \
		printf '  %-6s %s\n' offset $$t && mkdir -p $${t%/*} && cp build/offsets/$$s $$t; } || exit 1; done
	$(Q)for t in $(orphaned); do case "$$t" in $(OFFSET_DIR)/*.txt) ;; *) echo "$$t: outside $(OFFSET_DIR)" >&2; exit 1;; esac; \
		printf '  %-6s %s\n' remove $$t && rm $$t || exit 1; done

# dc.mk gives these goals their prerequisites, and dc-disc and dc-order
# their recipes.
# make help reads no dc.mk, so their lines stand here
## compile the sources with GCC, and link every image
dc:

## build a disc of make dc's link, in build/dc/disc/
dc-disc:

## build a disc with picture timing and display history
dc-pictures: dc-disc

## build and sum make dc's objects that need no disc
dc-check:

## run dc-check and compile body sources with stub data
dc-stubs:

## record where each of the kernel table's warm rows lies
dc-order:

# engine/engine.mk and its fragments give these goals their prerequisites,
# as dc.mk gives dc's; ENGINE.md says what each builds
## run the PC game headless from the disc for a count of frames
native:

## build the PC game from orig/'s disc, in build/engine/
pc:

## play the native game from Emerald Coast's start, in a window
play:

## check the engine's C ABI, and run the engine's tests
engine-test:

# The tests run make in checkouts of their own, with this make's executable,
# which the recipe names to them in MAKE. make runs a recipe line that names
# $(MAKE) even under -n, so the line names TEST_MAKE
TEST_MAKE = $(MAKE)
# Needs neither the disc nor SHC
## run the tests, and check the vendored tools' files
test:
	$(Q)env -u REGION MAKE=$(call quoted,$(TEST_MAKE)) PYTHONPATH=tools:tests $(python_cmd) -m unittest discover -s tests $(if $(VERBOSE),-v,-q)
	$(Q)env -u REGION $(python_cmd) tools/vendor.py --check

# Lint what changed since the last run that passed: clang-format the files
# edited since, or all of them when the style or the tool changes, and
# clang-tidy each C source whose text, headers or settings changed, against
# the stub bodies. make -k lint goes on past the first failure
## check C format, tidy, guards, asm, windows and tags
lint: build/lint/format.ok $(TIDIED) build/lint/asm.ok build/lint/tags.ok build/lint/guards.ok build/lint/asms.ok build/lint/windows.ok

## list each open @asm tag, and count the @asm tags by kind
review:
	$(Q)$(python_cmd) tools/tags.py --review $(call here,$(C_FILES)) $(ASM_SRC)

## format every C file in place
format: | $(LLVM)/clang-format
	$(Q)$(LLVM)/clang-format -i $(C_FILES) $(ENGINE_FILES)

# tools/progress.py reads each source's sections from its object, or its
# stub's, and asmsh's listing of each that holds assembly, so it waits for
# the links make check builds
## report what writes the code, and write README.md's numbers
progress: $(CHECKED)
	$(Q)$(python_cmd) tools/progress.py $(ROUTES)
	$(Q)$(python_cmd) tools/progress.py --write $(ROUTES)

## remove build/
clean:
	$(Q)rm -rf build
# make -j runs the goals at once, and rm -rf build would race their writes
ifneq ($(and $(filter clean,$(MAKECMDGOALS)),$(filter-out clean,$(MAKECMDGOALS))),)
$(error make clean takes no other goal)
endif
# make -j runs the goals at once, and accept's gates, each a make of its
# own in this checkout, would race the other goals' writes
ifneq ($(and $(filter accept,$(MAKECMDGOALS)),$(filter-out accept,$(MAKECMDGOALS))),)
$(error make accept takes no other goal)
endif
# make -j runs the goals at once, and dc-order writes the kernel table and
# order.txt that the link of make dc and dc-disc reads
ifneq ($(and $(filter dc-order,$(MAKECMDGOALS)),$(filter dc dc-disc dc-pictures build/dc/manifest.txt,$(MAKECMDGOALS))),)
$(error make dc-order takes no goal that links: make dc-order, then make dc)
endif

# The ## line directly above a goal says what it does. A variable's opens
# with the form a person gives it. HELP_HOST's row, where the host has one,
# comes last
## list these goals and variables
help:
	$(Q)awk -F: -v host='$(HELP_HOST)' \
		'/^## [A-Z0-9_]+=/ { variables = variables sprintf("%-20s%s\n", substr($$1, 4), substr($$0, length($$1) + 3)); next } \
		/^## / { does = substr($$0, 4); getline; printf "%-20s%s\n", $$1, does } \
		END { printf "%s", variables; if (split(host, row, ": ") == 2) printf "%-20s%s\n", row[1], row[2] }' $(MAKEFILE_LIST)

# make lint, or a build/lint/ goal, compiles no object but builds
# build/shckit, so it reads the tables and records CC's stamp, as a goal of
# COMPILING does
LINTING := $(filter lint build/lint/%,$(MAKECMDGOALS))
# engine/'s C and C++, which lint checks with clang-format, tools/tags.py,
# tools/guards.py and tools/asms.py alone, as clang-tidy reads the game's
# matching side, and make lists for those goals alone.
# engine/.clang-format-ignore names what no one writes by hand
ENGINE_FILES := $(if $(and $(filter lint format build/lint/%,$(MAKECMDGOALS)),$(wildcard engine)),\
	$(shell find engine -name '*.[ch]' -o -name '*.cpp'))
ifneq ($(REGIONAL),)
$(shell mkdir -p build)$(call keep,build/region.txt,$(REGION))
endif
ifneq ($(COMPILING),)
$(call record,$(DEFINES_SUB),$(filter -define=%,$(SHCFLAGS)))
$(call record,build/compilers.txt,$(COMPILERS_MK))
NEW_TABLE_RECORDS := $(filter-out $(wildcard $(foreach i,$(notdir $(IMAGE_HOMES)),build/tables/$i.txt)), \
	$(foreach i,$(notdir $(IMAGE_HOMES)),build/tables/$i.txt))
ifneq ($(NEW_TABLE_RECORDS),)
$(shell mkdir -p build/tables)
endif
$(foreach i,$(notdir $(IMAGE_HOMES)),$(call keep,build/tables/$i.txt,$(call image_tables,$i)))
ifneq ($(NEW_TABLE_RECORDS),)
$(shell TZ=UTC0 touch -t 197001010000 $(NEW_TABLE_RECORDS))
endif
endif
ifneq ($(COMPILING)$(LINTING),)
$(call record,build/tables.txt,$(sort $(filter config/%,$(TABLES))))
$(call record,build/headers.txt,$(sort $(filter %.h,$(C_FILES))))
endif

# Each object of a route whose sources can take another release waits for
# the stamp of its own. These lines come before build/headers.txt's, so make
# reaches the stamp first, as it does where a recipe's rule names it
$(call stamps,$(GAME_OBJ) $(GAME_STUB_OBJ) $(GAME_ASMCODE_OBJ) $(GAME_ASMCODE_STUB_OBJ),GAME)
$(call stamps,$(SDK_OBJ) $(SDK_STUB_OBJ) $(PATCHED_OBJ) $(PATCHED_STUB_OBJ) $(GRAFTED_OBJ) $(ASMCODE_OBJ) \
	$(SDK_ASMCODE_STUB_OBJ),SDK)
$(call stamps,$(RUNTIME_OBJ) $(GD_OBJ) $(GD_STUB_OBJ),RUNTIME)

# An empty recipe lets a side file its owner writes go missing without
# stopping make: an object's .d file, which keeps its header dependencies, a
# listing, .syms or an imported body. The owner, which depends on it, then
# runs again and writes it
ifneq ($(COMPILING),)
include build/deps.mk
$(C_OBJ): %.obj: %.d
$(C_OBJ:.obj=.d): ;
-include $(C_OBJ:.obj=.d)
$(GRAFTED_OBJ): %.obj: %_donor.d
$(GRAFTED_OBJ:.obj=_donor.d): ;
-include $(GRAFTED_OBJ:.obj=_donor.d)
endif
# A .d file names the headers its compile found, so an edit to one compiles
# it again. A header added or removed under ROOTS can change what a search
# finds, so each object depends on build/headers.txt, their inventory, too
$(C_OBJ): build/headers.txt
build/deps.mk: FORCE
	+$(Q)$(python_cmd) tools/deps.py build/deps.mk

$(C_OBJ) $(ASM_OBJ): Makefile $(COMPILERS_MK) $(if $(COMPILING),build/compilers.txt $(DEFINES_SUB))

$(GAME_OBJ): build/%.obj: %.c
	@$(call status,$(call label,$(game_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(GAME_INC))
	$(Q)$(call shc,$($(game_release)),$(GAME_INC),$<,-objectfile=$@ -code=machinecode $(GAME))

# A source of GAME_ASMCODE_C's builds on the game's route through assembly:
# its release writes the text under GAME, as the source takes it, and asmsh
# assembles it
$(GAME_ASMCODE_OBJ): build/%.obj: %.c $(R32_ID)
	@$(call status,$(call label,$(game_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(GAME_INC))
	$(Q)$(call shc,$($(game_release)),$(GAME_INC),$<,-objectfile=build/$*.src -code=asmcode $(GAME))
	$(Q)$(call asmsh,build/$*.src,$(ASMFLAGS))
	$(Q)touch $@

$(GEN_OBJ): build/%.obj: build/%.c $($(GAME_RELEASE)_ID)
	@$(call status,$(call label,$(GAME_RELEASE)),build/$*.c)
	$(Q)$(call depend,$(GEN_INC))
	$(Q)$(call shc,$($(GAME_RELEASE)),$(GEN_INC),$<,-objectfile=$@ -code=machinecode $(GAME))

$(SDK_OBJ): build/%.obj: %.c
	@$(call status,$(call label,$(sdk_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(SDK_INC))
	$(Q)$(call shc,$($(sdk_release)),$(SDK_INC),$<,-objectfile=$@ -code=machinecode $(SDK))

$(RUNTIME_OBJ): build/%.obj: %.c
	@$(call status,$(call label,$(runtime_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(RUNTIME_INC))
	$(Q)$(call shc,$($(runtime_release)),$(RUNTIME_INC),$<,-objectfile=$@ -code=machinecode $(RUNTIME))

$(PATCHED_OBJ): build/%.obj: %.c build/shckit tools/align.py tools/tool.py $(R32_ID)
	$(if $(PATCHES),,$(error $<: no PATCHES names the patches shckit applies to it))
	$(if $(POOLS),$(if $(ALIGN),,$(error $<: POOLS puts its pools on ALIGN's alignment, and it has no ALIGN)))
	@$(call status,$(call label,$(sdk_release)),$< (shckit $(PATCHES)$(if $(ALIGN),$(comma) align $(ALIGN)$(if $(POOLS), and pools))))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(PATCHED_INC))
	$(Q)$(call shc,$($(sdk_release)),$(PATCHED_INC),$<,-objectfile=build/$*.src -code=asmcode $(SDK))
	$(Q)build/shckit apply $(PATCHES:%=-p %) -o build/$*_patched.src build/$*.src
	$(if $(ALIGN),$(Q)$(python_cmd) tools/align.py $(if $(POOLS),--pools )$(ALIGN) build/$*_patched.src build/$*_aligned.src)
	$(Q)$(call asmsh,build/$*$(assembled).src,$(ASMFLAGS))
	$(Q)touch $@

# One release compiles a grafted source and its donor alike, and
# tools/graft.py sets four of the donor's functions in the first text, which
# the patches then read
$(GRAFTED_OBJ): build/%.obj: %.c $(DONOR_C) tools/graft.py tools/tool.py build/shckit $(R32_ID)
	$(if $(PATCHES),,$(error $<: no PATCHES names the patches shckit applies to it))
	@$(call status,$(call label,$(sdk_release)),$< and $(DONOR_C) (graft$(comma) shckit $(PATCHES)))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(SDK_INC))
	$(Q)$(call depend_donor,$(SDK_INC))
	$(Q)$(call shc,$($(sdk_release)),$(SDK_INC),$<,-objectfile=build/$*.src -code=asmcode $(SDK))
	$(Q)$(call shc,$($(sdk_release)),$(SDK_INC),$(DONOR_C),-objectfile=build/$*_donor.src -code=asmcode $(SDK))
	$(Q)$(python_cmd) tools/graft.py build/$*.src build/$*_donor.src build/$*_grafted.src
	$(Q)build/shckit apply $(PATCHES:%=-p %) -o build/$*_patched.src build/$*_grafted.src
	$(Q)$(call asmsh,build/$*_patched.src,$(ASMFLAGS))
	$(Q)touch $@

$(R26_SDK_OBJ): build/%.obj: %.c $(R26_ID)
	@$(call status,r26,$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(R26_SDK_INC))
	$(Q)$(call shc,$(R26),$(R26_SDK_INC),$<,-objectfile=$@ -code=machinecode $(SDK))

$(GD_OBJ): build/%.obj: %.c
	@$(call status,$(call label,$(runtime_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(GD_INC))
	$(Q)$(call shc,$($(runtime_release)),$(GD_INC),$<,-objectfile=$@ -code=machinecode $(SDK))

$(ASMCODE_OBJ): build/%.obj: %.c $(R32_ID)
	@$(call status,$(call label,$(sdk_release)),$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(ASMCODE_INC))
	$(Q)$(call shc,$($(sdk_release)),$(ASMCODE_INC),$<,-objectfile=build/$*.src -code=asmcode $(SDK))
	$(Q)$(call asmsh,build/$*.src,$(ASMFLAGS))
	$(Q)touch $@

$(ASM_OBJ): build/%.obj: %.src $(R32_ID)
	@$(call status,asm,$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(call asmsh,$<,$(ASMFLAGS))
	$(Q)touch $@

# tools/images.py and the modules it imports, and tools/config.py with them
IMAGE_TOOLS := tools/images.py tools/regions.py tools/tables.py tools/tool.py
CONFIG_TOOLS := tools/config.py $(IMAGE_TOOLS)
# tools/regions.py, the modules it imports and the table it reads. A tool
# that reads a source reads it through tools/regions.py, as the build's
# region compiles it
REGION_TOOLS := tools/regions.py tools/csource.py tools/layout.py tools/tables.py tools/tool.py config/regions.txt
# tools/csource.py and the modules it imports
C_TOOLS := $(REGION_TOOLS)
# shckit reads none of asmsh's conditionals. So it takes an assembly source
# that tests REGION as the build's region assembles it: the source's lines
# under build/view/, each line of another region's empty, so that each keeps
# its number. $(call region_src,SOURCES) is each of SOURCES, or its lines
# there
REGIONAL_SRC := $(shell grep -l '\\&REGION' /dev/null $(ASM_SRC))
region_src = $(foreach s,$1,$(if $(filter $s,$(REGIONAL_SRC)),build/view/$s,$s))
$(REGIONAL_SRC:%=build/view/%): build/view/%: % $(REGION_TOOLS)
	$(Q)mkdir -p $(@D)
	$(Q)$(python_cmd) tools/regions.py --lines $(REGION) $< > $@.tmp && mv $@.tmp $@
# tools/data.py and the modules it imports
DATA_TOOLS := tools/data.py tools/items.py tools/cdata.py $(C_TOOLS) tools/offsets.py \
	tools/shc_listing.py $(CONFIG_TOOLS)
# The float pass, tools/floats.py, with its modules and the modules they
# import, and tools/memory.py with those it imports: make dc's rules and the
# native slice's read both
FLOATS := tools/floats.py $(wildcard tools/float_*.py) $(C_TOOLS)
MEMORY_TOOLS := tools/memory.py $(C_TOOLS) $(CONFIG_TOOLS)

# dc.mk reads the lists, include directories and macros above. The orig/
# rules below read its DC_OBJ
ifneq ($(DC_MK_GOALS),)
include dc.mk
endif
ifneq ($(ENGINE_GOALS)$(filter pc,$(MAKECMDGOALS)),)
include engine/engine.mk
endif

# HEAD's commit, then a line for each path where the tree differs from it.
# make's scans read untracked files too, so --untracked-files=normal lists
# them even where git's configuration sets status.showUntrackedFiles=no
ACCEPT_STATE = git rev-parse --verify HEAD && git status --porcelain --untracked-files=normal
# Each gate is a run of this make's executable with no flag but accept's -j,
# and with the REGION accept's command line names.
# make hands its recipes its flags in MAKEFLAGS and MFLAGS and its depth in
# MAKELEVEL, and exports each variable its command line gives. accept unsets
# them all for each gate, and SH_ELF, which the environment may give. dc-check,
# dc, dc-disc, engine-test and test take SH_ELF, on their command lines. pc,
# native and engine-test read engine/mk/native.mk, whose rules take
# from the environment how the native slice builds, each setting in a
# variable named NATIVE or NATIVE_ and more, as NATIVE_HOST=windows builds
# it for Windows. accept unsets each variable of those names the
# environment gives, so a gate builds what it builds with none set. pc and
# native run none of
# SH_ELF's tools and take nothing on their command lines. pc builds the PC
# game, after the port's disc, and doesn't run it. native, after it, runs
# the game headless from the disc for its count of vsyncs, with no device:
# the gate holds that the game reaches them. test runs last, so that each
# GCC test runs with the toolchain the dc gates used
ACCEPT_MAKE = $(strip $(MAKE) $(filter -j%,$(MAKEFLAGS)) $(if $(filter command line environment,$(origin REGION)),REGION=$(REGION)))
ACCEPT_ENV = RETRY_WIBO_TIMEOUT=1
# The release gates always run stock audio, even in a shell set up for
# AICAflow. Direct an explicit variant build to the separate disc goal.
ACCEPT_AUDIO := AICAFLOW AICAFLOW_REPORT AICAFLOW_SFX_ONLY
ifneq ($(filter accept,$(MAKECMDGOALS)),)
ifneq ($(strip $(foreach v,$(filter $(ACCEPT_AUDIO),$(GIVEN)),$(if $(filter AICAFLOW,$v),$($v),$(filter-out 0,$($v))))),)
$(error make accept checks stock audio; use make dc-disc for AICAflow settings)
endif
endif
ACCEPT_DISC = build/dc/manifest.txt build/dc/link/1st_read/final.elf build/dc/disc/*
ifeq ($(REGION),jp)
ACCEPT_GATES = lint all check $(call quoted,dc-check SH_ELF=$(SH_ELF)) $(call quoted,dc SH_ELF=$(SH_ELF)) \
	$(call quoted,dc-disc SH_ELF=$(SH_ELF)) pc native $(call quoted,engine-test SH_ELF=$(SH_ELF)) \
	$(call quoted,test SH_ELF=$(SH_ELF))
# what the record sums once the gates pass: the release manifest, the port's
# manifest, 1ST_READ.BIN's final ELF and each file of the disc, which the
# dc-disc gate builds anew
ACCEPT_SUMS = $(CONFIG)/SHA256SUMS $(ACCEPT_DISC)
else
# The regional discs share the Dreamcast build. PC and native still need JP.
ACCEPT_GATES = lint all check $(call quoted,dc-disc SH_ELF=$(SH_ELF)) $(call quoted,test SH_ELF=$(SH_ELF))
ACCEPT_SUMS = $(CONFIG)/SHA256SUMS build/sums.txt build/checked.txt $(ACCEPT_DISC)
endif
ACCEPT_UNSET = MAKEFLAGS MFLAGS MAKELEVEL REGION SH_ELF $(ACCEPT_AUDIO) $(sort $(filter NATIVE NATIVE_%,$(.VARIABLES))) $(GIVEN)
# accept writes its record to build/accept.txt: HEAD's commit, the canonical
# region, each gate's status and command as the gate ends, then a line of
# sha256sum's for each of ACCEPT_SUMS (and the verified count for non-JP's
# build/sums.txt), and accepted once every gate has passed. So sha256sum -c
# on the sum lines ties the outputs to the commit and region whose gates
# passed. A record of a tree that differs from HEAD would be false, so accept
# refuses one before the gates and after them. Before them, the record lists
# each path that differs. After them, it says only that HEAD or the tree
# changed. A failed inspection of the tree, a failed sum, or a failed write to
# the record, stops accept. accept prints the record as it ends
## run every gate, lint to engine-test and test, at HEAD
accept:
	$(Q)rm -f build/accept.txt && mkdir -p build && state=$$($(ACCEPT_STATE)) || exit 1; \
	commit=$$(echo "$$state" | head -n 1); echo "commit   $$commit" > build/accept.txt || exit 1; \
	echo "region   $(REGION)" >> build/accept.txt && echo "audio    stock" >> build/accept.txt || exit 1; \
	if [ "$$state" != "$$commit" ]; then echo "$$state" | sed '1d; s/^/changed  /' | tee -a build/accept.txt; \
		echo "build/accept.txt: the tree differs from $$commit"; exit 1; fi; \
	for gate in $(ACCEPT_GATES); do \
		printf '  %-6s %s\n' gate "$(ACCEPT_MAKE) $$gate"; \
		env $(addprefix -u ,$(ACCEPT_UNSET)) $(ACCEPT_ENV) $(if $(value PYTHON),PYTHON=$(python_cmd)) \
			$(ACCEPT_MAKE) $$gate; status=$$?; \
		echo "gate     $$status  $(ACCEPT_MAKE) $$gate" >> build/accept.txt || exit 1; \
		[ $$status = 0 ] || exit $$status; \
	done; \
	state=$$($(ACCEPT_STATE)) || exit 1; [ "$$state" = "$$commit" ] || \
		{ echo 'changed  HEAD or the tree, as the gates ran' | tee -a build/accept.txt; exit 1; }; \
	$(if $(ACCEPT_SUMS),sums=$$(sha256sum $(ACCEPT_SUMS)) || exit 1; echo "$$sums" | sed 's/^/sum      /' >> build/accept.txt &&) \
	$(if $(filter build/sums.txt,$(ACCEPT_SUMS)),echo "verified $$(wc -l < build/sums.txt | tr -d ' ')  build/sums.txt" >> build/accept.txt &&) \
	echo accepted >> build/accept.txt && cat build/accept.txt

# Each object asmsh assembles depends on its listing, which
# tools/progress.py reads. asmsh can write the listing after the object, so
# each recipe touches its object last. The pattern is the recipes',
# build/%.obj, since $* takes the stem of a target's last static pattern rule
$(ASMCODE_OBJ) $(GAME_ASMCODE_OBJ) $(PATCHED_OBJ) $(GRAFTED_OBJ) $(ASM_OBJ): build/%.obj: build/%.lis
$(patsubst %.obj,%.lis,$(ASMCODE_OBJ) $(GAME_ASMCODE_OBJ) $(PATCHED_OBJ) $(GRAFTED_OBJ) $(ASM_OBJ)): ;

$(ZERO_INC_FILES):
	$(Q)mkdir -p $(@D)
	$(Q)echo 0 > $@

# Every stub object waits for the zero bodies, and every lint target for all
# the stub includes, through one target each, so make keeps one list of them,
# not a copy for each of thousands of targets. Each object's .d file names the
# includes its source reads, which then rebuild it
stub-bodies: $(ZERO_INC_FILES)
## write the stub .inc files the sources include, for clangd
stub-includes: stub-bodies $(TEXTS) $(VALUES)
$(STUB_OBJ): | stub-bodies

$(TEXTS): build/stub/%/text.inc: %.c $(DATA_TOOLS)
	$(Q)$(python_cmd) tools/data.py --texts $< $@

$(VALUES): build/stub/%/values.inc: %.c $(DATA_TOOLS)
	$(Q)$(python_cmd) tools/data.py --values $< $@

# A stub builds with zero bodies and values and placeholder texts, and writes
# the listing whose offsets tools/data.py --offsets reads. This rule's stubs
# pass their options in a response file, since a Kamui stub's command line
# overflows SHC's parameter buffer. SHC, or asmsh for a stub that builds
# through assembly, can write the listing after the object, which depends on
# it, so the object is touched last
$(GAME_STUB_OBJ): build/stub/%.obj: %.c
	@$(call status,$(call label,$(game_release)),$< (stubs))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(STUB_INC))
	$(Q)printf '%s\n' '-objectfile=$@' '-listfile=$(@:.obj=.lis)' '-show=object' '-code=machinecode' $(GAME) > $@.sub
	$(Q)$(call shc,$($(game_release)),$(STUB_INC),$<,-sub=$@.sub)
	$(Q)touch $@
# A loader SDK member's command line overflows SHC's parameter buffer too
$(SDK_STUB_OBJ): build/stub/%.obj: %.c
	@$(call status,$(call label,$(sdk_release)),$< (stubs))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(SDK_STUB_INC))
	$(Q)printf '%s\n' '-objectfile=$@' '-listfile=$(@:.obj=.lis)' '-show=object' '-code=machinecode' $(SDK) > $@.sub
	$(Q)$(call shc,$($(sdk_release)),$(SDK_STUB_INC),$<,-sub=$@.sub)
	$(Q)touch $@
# Patched sources' stubs take their route, and asmsh's listing
$(PATCHED_STUB_OBJ): build/stub/%.obj: %.c build/shckit $(R32_ID)
	$(if $(PATCHES),,$(error $<: no PATCHES names the patches shckit applies to its stub))
	@$(call status,$(call label,$(sdk_release)),$< (stubs$(comma) shckit $(PATCHES)))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(SDK_STUB_INC))
	$(Q)$(call shc,$($(sdk_release)),$(SDK_STUB_INC),$<,-objectfile=$(@:.obj=.src) -code=asmcode $(SDK))
	$(Q)build/shckit apply $(PATCHES:%=-p %) -o $(@:.obj=_patched.src) $(@:.obj=.src)
	$(Q)$(call asmsh,$(@:.obj=_patched.src),$(ASMFLAGS))
	$(Q)touch $@
# A stub of the game's route through assembly takes that route, and asmsh's
# listing, as a patched stub does
$(GAME_ASMCODE_STUB_OBJ): build/stub/%.obj: %.c $(R32_ID)
	@$(call status,$(call label,$(game_release)),$< (stubs))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(STUB_INC))
	$(Q)$(call shc,$($(game_release)),$(STUB_INC),$<,-objectfile=$(@:.obj=.src) -code=asmcode $(GAME))
	$(Q)$(call asmsh,$(@:.obj=.src),$(ASMFLAGS))
	$(Q)touch $@
# A stub of GD_C takes its route, as its source's own object does
$(GD_STUB_OBJ): build/stub/%.obj: %.c
	@$(call status,$(call label,$(runtime_release)),$< (stubs))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(GD_STUB_INC))
	$(Q)printf '%s\n' '-objectfile=$@' '-listfile=$(@:.obj=.lis)' '-show=object' '-code=machinecode' $(SDK) > $@.sub
	$(Q)$(call shc,$($(runtime_release)),$(GD_STUB_INC),$<,-sub=$@.sub)
	$(Q)touch $@
# A stub of SDK_ASMCODE_C takes its route through assembly, and asmsh's
# listing, as a patched stub does
$(SDK_ASMCODE_STUB_OBJ): build/stub/%.obj: %.c $(R32_ID)
	@$(call status,$(call label,$(sdk_release)),$< (stubs))
	$(Q)mkdir -p $(@D)
	$(Q)$(call depend,$(SDK_STUB_INC))
	$(Q)$(call shc,$($(sdk_release)),$(SDK_STUB_INC),$<,-objectfile=$(@:.obj=.src) -code=asmcode $(SDK))
	$(Q)$(call asmsh,$(@:.obj=.src),$(ASMFLAGS))
	$(Q)touch $@
# A text.inc or values.inc changes with its source, so only that source's
# stub depends on it
$(TEXTS:build/stub/%/text.inc=build/stub/%.obj): build/stub/%.obj: build/stub/%/text.inc
$(VALUES:build/stub/%/values.inc=build/stub/%.obj): build/stub/%.obj: build/stub/%/values.inc
$(STUB_OBJ): %.obj: %.lis
$(STUB_OBJ:.obj=.lis): ;

# A source's reads search the include directories SHC searches for it, so
# they name the files its compile reads. READ_AS is, for each source with
# reads, the object whose rule above gives them their directories: a body
# source's stub, so that its reads name its stub bodies, and any other
# source's object. $(call reads_of,OBJECTS) gives the reads of each of
# OBJECTS among READ_AS, and READS_INC is the directories their rule
# passes to depend
READ_AS  := $(STUB_OBJ) $(filter-out $(STUB_OBJ:build/stub/%=build/%),$(READS:build/reads/%.d=build/%.obj))
reads_of = $(patsubst build/%.obj,build/reads/%.d,$(patsubst build/stub/%,build/%,$(filter $(READ_AS),$1)))
$(call reads_of,$(GAME_OBJ) $(GAME_ASMCODE_OBJ)): READS_INC = $(GAME_INC)
$(call reads_of,$(SDK_OBJ) $(GRAFTED_OBJ)): READS_INC = $(SDK_INC)
$(call reads_of,$(RUNTIME_OBJ)): READS_INC = $(RUNTIME_INC)
$(call reads_of,$(GD_OBJ)): READS_INC = $(GD_INC)
$(call reads_of,$(PATCHED_OBJ)): READS_INC = $(PATCHED_INC)
$(call reads_of,$(R26_SDK_OBJ)): READS_INC = $(R26_SDK_INC)
$(call reads_of,$(ASMCODE_OBJ)): READS_INC = $(ASMCODE_INC)
$(call reads_of,$(GAME_STUB_OBJ) $(GAME_ASMCODE_STUB_OBJ)): READS_INC = $(STUB_INC)
$(call reads_of,$(SDK_STUB_OBJ) $(PATCHED_STUB_OBJ) $(SDK_ASMCODE_STUB_OBJ)): READS_INC = $(SDK_STUB_INC)
$(call reads_of,$(GD_STUB_OBJ)): READS_INC = $(GD_STUB_INC)
# The host's C compiler writes a source's reads by depend, the command that
# writes an object's .d file. The reads are their own rule's target, so
# they depend on each file they name. They depend too on CC's stamp, on the
# headers' inventory and on the record of their command, which recorded
# keeps with the reads' own include directories, so they are written again
# where the command changes, and on no other edit to the Makefile or
# compilers.mk. A body source's wait for the zero bodies and depend
# on its texts and values, as its stub does. The record of reads already in
# place is adopted's, dated the epoch, so its first write writes none of
# them again. Only a goal that compiles reads the reads, so only it keeps
# their records, and make makes the records' directories for it
define write_reads
$(Q)mkdir -p $(@D)
$(Q)$(call depend,$(READS_INC))
endef
reads_recorded = $(if $(COMPILING),$(call adopted,$1,$2))
ifneq ($(COMPILING),)
$(shell mkdir -p $(sort $(dir $(READS))))
endif
.SECONDEXPANSION:
$(READS): build/reads/%.d: %.c build/headers.txt build/tools/cc.id $$(call reads_recorded,$$*.c,write_reads)
	$(write_reads)
$(call reads_of,$(STUB_OBJ)): | stub-bodies
$(TEXTS:build/stub/%/text.inc=build/reads/%.d): build/reads/%.d: build/stub/%/text.inc
$(VALUES:build/stub/%/values.inc=build/reads/%.d): build/reads/%.d: build/stub/%/values.inc
# For a goal that compiles, make reads each of the reads that is there as
# the rule it is, so a change to a file one names writes it again. $(eval)
# reads them, and make includes none: an included file that a rule writes
# is a makefile, which make brings up to date as it starts, whatever the
# goal and under make -n too
ifneq ($(COMPILING),)
$(foreach r,$(READS),$(eval $(file <$r)))
endif

# A body source's table of offsets, one of OFFSETS, records where its data
# sits in the original, and the stub build measures it. tools/data.py
# --offsets writes the table the stub build gives, one of BUILT_OFFSETS,
# from the stub's listing, which the stub's object stands for, and from the
# headers the source's reads name. The table's .ok holds the tracked table
# to that one, byte for byte
define hold_offsets
$(Q)cmp -s $< build/offsets/$*.txt || (echo "$<: differs from build/offsets/$*.txt, which $*.c's stub build gives." \
	"make offsets writes it on x86 Linux; see TOOLCHAIN.md#stub-and-full-builds"; false)
$(Q)touch $@
endef
offsets_recorded = $(if $(COMPILING),$(call adopted,$1,$2))
$(BUILT_OFFSETS): build/offsets/%.txt: %.c build/stub/%.obj build/reads/%.d $(DATA_TOOLS)
	$(Q)$(python_cmd) tools/data.py --offsets $< build/stub/$*.lis build/reads/$*.d $@
$(BUILT_OFFSETS:.txt=.ok): build/offsets/%.ok: $$(call offsets_of,$$*) build/offsets/%.txt $$(call offsets_recorded,$$(call offsets_of,$$*),hold_offsets)
	$(hold_offsets)
# A body source with no table stops make where a rule comes to read the
# table, on any host and under make -n too
$(filter-out $(wildcard $(OFFSETS)),$(OFFSETS)):
	$(error $@: missing; it records where $(@:$(OFFSET_DIR)/%.txt=%.c)'s data sits in the original. make offsets writes it on x86 Linux; a renamed source takes a git mv; see TOOLCHAIN.md#stub-and-full-builds)
# $(orphaned) is each of the region's tables under offsets/$(REGION)/ that is
# no body source's, constrained strictly to the validated OFFSET_DIR
orphaned = $(if $(filter offsets/%,$(OFFSET_DIR)),$(filter $(OFFSET_DIR)/%.txt,$(sort $(filter-out $(OFFSETS),$(shell [ ! -d $(OFFSET_DIR) ] || find $(OFFSET_DIR) -name '*.txt')))),$(error invalid OFFSET_DIR=$(OFFSET_DIR)))

# A source's object waits for its bodies, which tools/data.py --bodies
# reads from the disc, finding each by the offset the source's table of
# offsets gives, with the types of the headers its reads name. The rule
# names no stub object and no listing, so the bodies need no SHC. Its
# bodies.txt records their spans, and stands for them as a target. For
# a goal of the matching build, the bodies wait for the check of the
# source's table of offsets too, so that a table that differs from the stub
# build's stops make before a step reads the bodies. The check is the
# matching build's: make dc, and a file named alone, wait for none. The
# bodies depend on the record of their command too, bodies.txt.cmd beside
# them, which disc_recorded keeps with BODIES_IMAGE, the image the source's
# link names: an edit to the command writes them again, and no other edit
# to the Makefile writes any. A rule of its own names the record: make 4.4
# works out the prerequisites of a rule that names one through
# .SECONDEXPANSION only once it comes to the rule's target, and until then a
# pattern rule, as generate's, takes none of them for a file that ought to
# exist
$(BODY_C:%.c=build/%.obj): build/%.obj: build/gen/%/bodies.txt
ifneq ($(filter $(MATCHING_GOALS),$(or $(MAKECMDGOALS),all)),)
$(BODY_C:%.c=build/gen/%/bodies.txt): build/gen/%/bodies.txt: | build/offsets/%.ok
endif
$(foreach i,$(GEN_INC_FILES),$(eval $(dir $i)bodies.txt: $i))
$(GEN_INC_FILES): ;
write_bodies = $(python_cmd) tools/data.py --bodies $(call disc_image,$(BODIES_IMAGE)) $< $(call offsets_of,$(<:.c=)) \
	build/reads/$(<:.c=.d) $(@D) $(BODIES_IMAGE)
define bodies
build/gen/$(1:.c=)/bodies.txt: private BODIES_IMAGE := $2
build/gen/$(1:.c=)/bodies.txt: $1 $(call offsets_of,$(1:.c=)) build/reads/$(1:.c=.d) $(call disc_image,$2) $(call verified,$(call disc_image,$2)) $(call tables,$2) $(DATA_TOOLS)
	@$$(call status,body,$$<)
	$$(Q)$$(write_bodies)
endef
$(foreach f,$(BODY_C),$(eval $(call bodies,$f,$(call home,$f))))
$(BODY_C:%.c=build/gen/%/bodies.txt): build/gen/%/bodies.txt: $$(call disc_recorded,$$*.c,write_bodies)

# A gen/ range's C: the definitions CONFIG's IMAGE/data.txt gives it, read
# from the disc. Its .c.d file names the sources and headers whose types lay
# out its rows of C types. It depends on the record of its command, as the
# bodies do
write_range = $(python_cmd) tools/data.py $< $(@:build/%=%) $@
define generate
build/gen/$1/%.c: $(call disc_image,$1) $(call verified,$(call disc_image,$1)) $(call tables,$1) $(call image_dir,$1)/data.txt $(DATA_TOOLS) \
		$$$$(call disc_recorded,$(call disc_image,$1),write_range)
	@$$(call status,data,$$@)
	$$(Q)$$(write_range)
endef
$(foreach conf,$(GEN_CONF),$(eval $(call generate,$(conf))))

$(GEN:%.c=build/%.c): build/%.c: build/%.syms build/%.c.d
$(GEN:%.c=build/%.syms) $(GEN:%.c=build/%.c.d): ;
ifneq ($(COMPILING),)
-include $(GEN:%.c=build/%.c.d)
endif

# An image's content: its gen/ ranges' data as one C file for GCC, which
# tools/content.py writes from data.txt with its record, content.txt, and
# its check's content.ld and content.bin, each written again when deleted.
# A name it takes from another image's gen/ range takes the type that
# image's data.txt gives, and its .d file names each data.txt it read, so a
# change to one rewrites only the contents that read it. A text it copies
# takes its address from its source's bodies.txt, so the content waits for
# the bodies of each source the image places, and its .d file names the
# bodies.txt it read. make reads these rules for every goal: without them,
# generate's pattern would make content.c as a range's C. It reads the .d
# files for any goal that compiles, content.c itself among them, not only
# for make dc's. The content depends on the record of its command, which a
# rule of its own names, as the bodies' does: the content's rule names
# CONFIG's IMAGE/data.txt, so that generate's pattern takes a missing one for
# a file that ought to exist, and stops make
write_content = $(python_cmd) tools/content.py $< $@
define content
build/gen/$1/content.c: $(call disc_image,$1) $(call verified,$(call disc_image,$1)) $(call tables,$1) $(call image_dir,$1)/data.txt tools/content.py tools/stages.py tools/memory.py tools/bodies.py $(DATA_TOOLS) | $(patsubst build/$1/%.bin,build/gen/%/bodies.txt,$(filter build/$1/%,$(BODY_LINKS)))
	@$$(call status,data,$$@)
	$$(Q)$$(write_content)
endef
$(foreach conf,$(GEN_CONF),$(eval $(call content,$(conf))))
$(GEN_CONF:%=build/gen/%/content.c): build/gen/%/content.c: $$(call disc_recorded,$$(call disc_image,$$*),write_content)
$(GEN_CONF:%=build/gen/%/content.c): build/%.c: build/%.txt build/%.ld build/%.bin
$(foreach suffix,txt ld bin,$(GEN_CONF:%=build/gen/%/content.$(suffix))): ;
ifneq ($(COMPILING),)
$(GEN_CONF:%=build/gen/%/content.c): build/%.c: build/%.d
$(GEN_CONF:%=build/gen/%/content.d): ;
-include $(GEN_CONF:%=build/gen/%/content.d)
endif
# A header added or removed under ROOTS can change the types a generator
# finds, as it can an object's search, so each range's C and each content
# depends on build/headers.txt too
$(GEN:%.c=build/%.c) $(GEN_CONF:%=build/gen/%/content.c): build/headers.txt

# build/prskit decodes each .PRS file the build reads to build/gen/img/. The
# .BIN depends on the record of its command, as the bodies do. DECODES names
# each .BIN, so a static pattern rule builds it: make 4.3 finds no rule for a
# .BIN another rule needs where the pattern rule alone names the record
define decompress
$(Q)mkdir -p $(@D)
$(Q)build/prskit decompress $< $@
endef
DECODES := $(sort $(patsubst $(DISC_DIR)/%.PRS,build/gen/img/%.BIN,$(filter $(DISC_DIR)/%.PRS,$(DISC) $(ALIASES) $(MOTIONS))))
$(DECODES): build/gen/img/%.BIN: orig/$(DISC_DIR)/%.PRS build/verified/$(DISC_DIR)/%.PRS.ok build/prskit \
		$$(call disc_recorded,orig/$(DISC_DIR)/$$*.PRS,decompress)
	$(decompress)

$(filter-out $(PATCHED_OBJ),$(C_OBJ) $(ASM_OBJ)): $$(unaligned)
$(LINKS): build/%.bin: $$(call object,$$*) $$(call tables,$$(call image,$$*)) tools/link.py tools/shc_object.py \
		$(CONFIG_TOOLS) $(R32_ID)
	@$(call status,link,$@)
	$(Q)$(python_cmd) tools/link.py $< $(call image,$*)

$(STUB_LINKS): build/stub/%.bin: $$(call stub_object,$$*) $$(call tables,$$(call image,$$*)) tools/link.py \
		tools/shc_object.py $(CONFIG_TOOLS) $(R32_ID)
	@$(call status,link,$@)
	$(Q)$(python_cmd) tools/link.py $< $(call image,$*)

# Build each image from its linked bytes and fill, which tools/splice.py
# checks against the original: the file in orig/, or for a .PRS file the .BIN
# build/gen/img/ decodes it to. A stored byte nothing writes fails the splice
# rather than fall back to the original's. The disc's data comes in through
# the sources and gen/ ranges that import it
splice = $(python_cmd) tools/splice.py $< $@ $(if $(VERBOSE),--verbose) $(ROUTES)
SPLICE_TOOLS := tools/splice.py tools/bodies.py $(REGION_TOOLS) $(CONFIG_TOOLS) tools/link.py tools/shc_object.py \
	tools/code_ranges.py
$(addprefix build/,$(filter %.BIN,$(DISC))): build/%: orig/% build/verified/%.ok $(SPLICE_TOOLS)
	$(Q)mkdir -p $(@D)
	$(Q)$(splice)

$(DECODED): build/$(DISC_DIR)/%.BIN: build/gen/img/%.BIN $(SPLICE_TOOLS)
	$(Q)mkdir -p $(@D)
	$(Q)$(splice)

# An image's links reach it through build/deps.mk alone, which make reads
# only for a goal that compiles. Each image depends on R32's stamp itself,
# as its links do, so no goal reaches one without the stamp
$(IMAGES): $(R32_ID)

# Link each image's objects in one pass, apart from the splice, and compare
# the result with the spliced image, which the splicer has checked against
# the disc. make relink runs it, and make doesn't. The objects come up to
# date with the spliced image, whose links read them
$(RELINKED): build/relink/%.bin: $$(call spliced,$$*) $$(call tables,$$*) tools/relink.py tools/link.py \
		tools/shc_object.py $(CONFIG_TOOLS) tools/kept.py tools/code_ranges.py $(R32_ID)
	@$(call status,relink,$(call spliced,$*))
	$(Q)$(python_cmd) tools/relink.py $* $(call spliced,$*) $(if $(VERBOSE),--verbose)

# The shift test, once an image's whole link matches its splice: link it at
# two shifted bases too, and list the words that keep a value in its span,
# each with $(CONFIG)/kept.txt's reason. relink.py links it at its base again
# and rewrites build/relink/IMAGE.bin, so it compares that link with the
# splice again
$(FIXED): build/relink/%/fixed.txt: build/relink/%.bin $(CONFIG)/kept.txt
	$(Q)$(python_cmd) tools/relink.py $* $(call spliced,$*) --shift

build/relink/fixed.txt: $(FIXED)
	$(Q)cat $^ > $@
	@$(call status,fixed,$@)

build/%.PRS: build/%.BIN build/prskit
	$(Q)build/prskit compress $< $@

# Check an original file against the region's SHA256SUMS before anything
# reads it, so a wrong or partial one is named as such
.PRECIOUS: build/verified/%.ok
build/verified/%.ok: orig/% $(CONFIG)/SHA256SUMS
	$(Q)mkdir -p $(@D)
	$(Q)awk '$$2 == "$<"' $(CONFIG)/SHA256SUMS | grep -q . || (echo '$<: not in $(CONFIG)/SHA256SUMS'; false)
	$(Q)awk '$$2 == "$<"' $(CONFIG)/SHA256SUMS | sha256sum -c --quiet - || { $(python_cmd) tools/regions.py --whose "$<" --for "$(REGION)"; echo '$<: not the original file; replace it'; false; }
	$(Q)touch $@

# Take the original files from orig/, extracting those it lacks from a GDI
# image there
MISSING := $(filter-out $(wildcard $(ORIG)),$(ORIG))
ifneq ($(MISSING),)
ifeq ($(FOUND),0)
# $1's words, as a sentence lists them: A, B and C
listed = $(if $(word 3,$1),$(firstword $1)$(comma) $(call listed,$(wordlist 2,$(words $1),$1)),$(subst $(space), and ,$1))
LACKS   := $(MISSING:orig/%=%)
# With none of the files in orig/, name those at its top and count those
# under the disc's directory; with some, name the first three it lacks and count the rest
ifeq ($(MISSING),$(ORIG))
LACKING := holds none of the $(words $(ORIG)) files the build needs: $(call listed,$(filter-out $(DISC_DIR)/%,$(LACKS)) $(words $(filter $(DISC_DIR)/%,$(LACKS)))) under $(DISC_DIR)/
IN_ORIG := no disc
else
LACKING := lacks $(words $(LACKS)) of the $(words $(ORIG)) files the build needs: $(if $(word 4,$(LACKS)),$(call listed,$(wordlist 1,3,$(LACKS)) $(words $(wordlist 4,$(words $(LACKS)),$(LACKS)))) more,$(call listed,$(LACKS)))
IN_ORIG := incomplete disc
endif
define ORIG_HELP
orig/ $(LACKING).
  Put them in orig/ as the disc names them, or put the disc's .gdi and its tracks there.$(WITHOUT_DISC)
endef
$(MISSING):
	$(info $(ORIG_HELP))
	$(error $(IN_ORIG) in orig/)
# Building the images or GCC's objects, say what orig/ lacks before any
# compile, not after the images whose files it holds, and before dc.mk
# builds the toolchain or fetches a file of SH4ZAM's, where it does either
ifneq ($(filter all relink shift dc dc-disc dc-pictures dc-order pc,$(or $(MAKECMDGOALS),all)),)
$(C_OBJ) $(ASM_OBJ) $(DC_OBJ) $(PINNED_GCC) $(SH4ZAM): | $(MISSING)
endif
else ifneq ($(FOUND),1)
$(MISSING):
	$(error orig/ has $(FOUND) .gdi files, and make takes one: $(GDI_IMAGE))
else
# Check every extracted file against SHA256SUMS before moving any into
# orig/, so a failed check leaves orig/ as it was. A file SHA256SUMS gives no
# line fails before sha256sum -c reads its empty list, which GNU's fails and
# macOS's passes. Building the images, make extracts before it compiles, so a
# wrong .gdi fails first. Building GCC's objects, it does the same, and
# extracts before dc.mk builds the toolchain or fetches a file of SH4ZAM's
$(MISSING): unpack
ifneq ($(filter all relink shift dc dc-disc dc-pictures dc-order pc,$(or $(MAKECMDGOALS),all)),)
$(C_OBJ) $(ASM_OBJ) $(DC_OBJ) $(PINNED_GCC) $(SH4ZAM): | unpack
endif
unpack: build/gdi
	@$(call status,gdi,$(GDI_IMAGE))
	$(Q)rm -rf build/unpack
	$(Q)build/gdi extract $(call quoted,$(GDI_IMAGE)) build/unpack $(MISSING:orig/%=%)
	$(Q)for f in $(MISSING:orig/%=%); do \
		rows=$$(awk -v f="orig/$$f" '$$2 == f { print $$1 "  build/unpack/" substr(f, 6) }' $(CONFIG)/SHA256SUMS); \
		[ -n "$$rows" ] || { echo "orig/$$f: not in $(CONFIG)/SHA256SUMS"; exit 1; }; \
		echo "$$rows" | sha256sum -c --quiet --status - || { $(python_cmd) tools/regions.py --whose "build/unpack/$$f" --for "$(REGION)" --path "$$f"; echo $(call quoted,$(GDI_IMAGE))": its $$f isn't the original"; exit 1; }; \
	done
	$(Q)for f in $(MISSING:orig/%=%); do \
		mkdir -p "$$(dirname "orig/$$f")" && mv "build/unpack/$$f" "orig/$$f" || exit 1; \
	done
endif
endif

# The host utilities vendored under tools/, as tools/vendor.py's TOOLS names
# them. vendor.py --check reads each one's directory, so the directories are
# prerequisites too: adding or removing a file reruns it
VENDORED := gdi prskit shckit
build/tools/vendored.ok: tools/SHA256SUMS $(VENDORED:%=tools/%) $(wildcard $(VENDORED:%=tools/%/*)) \
		tools/vendor.py tools/sums.py $(IMAGE_TOOLS)
	$(Q)$(python_cmd) tools/vendor.py --check
	$(Q)mkdir -p $(@D) && touch $@

# The vendored tools build with their repositories' flags, once the check
# passes; a rerun of the check rebuilds none of them. CC's stamp, a record,
# holds its command, not hashes, so another compiler or another flag in CC
# rebuilds them, and a new release of the host's compiler doesn't. make
# lint, which builds build/shckit, writes it too. build/tools/host.cmd, a
# record beside it, holds HOSTFLAGS and the text of host_cc, which builds
# each tool, so the tools build again where their command changes, and on
# no other edit to the Makefile. Its first write, as CC's stamp's, builds
# none of them again
HOSTFLAGS := -std=c99 -Wall -Wextra -Wpedantic -O2
define host_cc
$(Q)mkdir -p $(@D)
$(Q)$(CC) $(HOSTFLAGS) -o $@ tools/$*/$*.c $<
endef
ifneq ($(COMPILING)$(LINTING),)
$(call record,build/tools/cc.id,$(CC))
$(call record,build/tools/host.cmd,$(HOSTFLAGS) $(value host_cc))
endif
$(VENDORED:%=build/%): build/%: tools/%/main.c $$(wildcard tools/$$*/*) build/tools/host.cmd build/tools/cc.id | \
		build/tools/vendored.ok
	@$(call status,cc,$@)
	$(host_cc)

ifneq ($(RUNS_SHC),)
# make dc, make dc-disc, make dc-check, make dc-order, make pc and a make of
# a file under build/dc/ run no SHC: a body source's bodies come by its table of offsets,
# and by no stub's listing. So a make that compiles for them alone leaves
# the five stamps as they are, and stops on no wibo or release that isn't
# there
$(eval $(call stamp,wibo,$(WIBO),$(WIBO),$(SHC_GOALS)))
$(if $(filter R10,$(USED_RELEASES)),$(eval $(call stamp,r10,$(R10)/shc.exe,$(R10)/*,$(SHC_GOALS))))
$(if $(filter R26,$(USED_RELEASES)),$(eval $(call stamp,r26,$(R26)/shc.exe,$(R26)/*,$(SHC_GOALS))))
$(if $(filter R32,$(USED_RELEASES)),$(eval $(call stamp,r32,$(R32)/shc.exe,$(R32)/*,$(SHC_GOALS))))
$(if $(filter V51R03,$(USED_RELEASES)),$(eval $(call stamp,v51r03,$(V51R03)/shc.exe,$(V51R03)/*,$(SHC_GOALS))))

tools/wibo-i686:
	@$(call status,fetch,$@)
	$(Q)$(call fetch,https://github.com/decompals/wibo/releases/download/1.2.0/$(@F),$@)
	$(Q)chmod +x $@

# Unpack beside the release, and put it in place only once whole. Its file
# names go to lowercase: R32's archive holds LNK.EXE and LBR.EXE
tools/shc-%/shc.exe:
	@$(call status,fetch,tools/shc-$*.tar.gz)
	$(Q)$(call fetch,https://github.com/decompme/compilers/releases/download/compilers/shc-$*.tar.gz,tools/shc-$*.tar.gz)
	@$(call status,tar,$(@D))
	$(Q)rm -rf $(@D).part && mkdir -p $(@D).part
	$(Q)tar -xzf tools/shc-$*.tar.gz -C $(@D).part --strip-components=1
	$(Q)cd $(@D).part && for f in *; do l=$$(echo "$$f" | tr A-Z a-z); [ "$$f" = "$$l" ] || mv "$$f" "$$l"; done
	$(Q)for f in shc asmsh lnk cnvs; do [ -f $(@D).part/$$f.exe ] || { echo "$(@D): no $$f.exe"; exit 1; }; done
	$(Q)rm -rf $(@D) && mv $(@D).part $(@D)
	$(Q)rm tools/shc-$*.tar.gz
else
# A host that runs no SHC stamps and fetches none of this. A rule that
# depends on a stamp, as each rule that runs SHC, asmsh, lnk or cnvs does,
# or on a download, stops make here, under make -n too, and the message
# names the file
$(ALL_SHC_IDS) tools/wibo-i686: FORCE
	$(error $(call no_shc,$@))
tools/shc-%/shc.exe: FORCE
	$(error $(call no_shc,$@))
endif

# pip installs the wheels tools/SHA256SUMS lists, and no other package. It
# is forced, since it leaves alone a wheel it finds installed, even one whose
# tool was deleted. INSTALLED is removed just before pip and written once
# both tools are in place, so an install cut short is made again, and a
# recipe that stops before pip leaves the install it found. make 4.3 deletes
# a grouped target whose recipe fails, so the tools are precious. A host
# with no WHEEL has no wheels to install, and the recipe stops make there,
# under make -n too
.PRECIOUS: $(CLANG_TOOLS)
$(CLANG_TOOLS) &: $(if $(UNINSTALLED),FORCE)
	$(if $(WHEEL),,$(error $(no_wheel)))
	@$(call status,fetch,$(CLANG_FORMAT_WHEEL))
	$(Q)mkdir -p tools/llvm && $(call fetch,https://files.pythonhosted.org/packages/py2.py3/c/clang-format/$(notdir $(CLANG_FORMAT_WHEEL)),$(CLANG_FORMAT_WHEEL))
	@$(call status,fetch,$(CLANG_TIDY_WHEEL))
	$(Q)$(call fetch,https://files.pythonhosted.org/packages/py2.py3/c/clang-tidy/$(notdir $(CLANG_TIDY_WHEEL)),$(CLANG_TIDY_WHEEL))
	@$(call status,venv,tools/llvm)
	$(Q)$(python_cmd) -m venv tools/llvm
	$(Q)rm -f $(INSTALLED)
	$(Q)$(LLVM)/pip install -q --no-index --no-deps --force-reinstall $(CLANG_FORMAT_WHEEL) $(CLANG_TIDY_WHEEL)
	$(Q)rm $(CLANG_FORMAT_WHEEL) $(CLANG_TIDY_WHEEL)
	$(Q)for t in $(notdir $(CLANG_TOOLS)); do [ -x $(LLVM)/$$t ] || { echo "$(LLVM): no $$t"; exit 1; }; done
	$(Q)$(wheel_sums) > $(INSTALLED)

# clang-tidy takes a source's settings from the nearest .clang-tidy in its
# directory or above, and one that sets InheritParentConfig applies over the
# next one up. Each check depends on every one, and on their inventory
TIDY_CONFIGS := .clang-tidy $(shell find $(ROOTS) -name .clang-tidy) build/lint/configs.txt
ifneq ($(LINTING),)
$(call record,build/lint/configs.txt,$(sort $(filter-out build/%,$(TIDY_CONFIGS))))
endif
# build/lint/files.txt is the inventory of the files the checks below read.
# Each check depends on it, so a file that joins or leaves, as one renamed
# keeps its date, has each check run again: asms.py fails a row of
# config/asms.txt that answers nothing, and tags.py reads a source's path
ifneq ($(LINTING),)
$(call record,build/lint/files.txt,$(sort $(C_FILES) $(ENGINE_FILES) $(ASM_SRC)))
endif

# The files format.ok checks: every C file when .clang-format, clang-format
# or the inventory changed, else the C files edited since its last pass
formatted = $(if $(filter-out %.c %.h %.cpp,$?),$(C_FILES) $(ENGINE_FILES),$(filter %.c %.h %.cpp,$?))
build/lint/format.ok: $(C_FILES) $(ENGINE_FILES) .clang-format $(wildcard engine/.clang-format*) \
		$(LLVM)/clang-format build/lint/files.txt
	@$(call status,format,$(words $(formatted)) of $(words $(C_FILES) $(ENGINE_FILES)) files)
	$(Q)$(LLVM)/clang-format --dry-run -Werror $(formatted)
	$(Q)mkdir -p $(@D) && touch $@

# compile_flags.txt defines Japan's REGION and each region's macro, for an
# editor. TIDY_REGION is the build's in their place
TIDY_REGION = $(foreach d,$(REGION_CPP),--extra-arg=$(firstword $(subst =, ,$(d:-D%=-U%))) --extra-arg=$d)
$(TIDIED): build/lint/%.tidy: % compile_flags.txt $(TIDY_CONFIGS) build/headers.txt $(LLVM)/clang-tidy | stub-includes
	@$(call status,tidy,$<)
	$(Q)mkdir -p $(@D)
	$(Q)$(LLVM)/clang-tidy --quiet $(TIDY_REGION) $(foreach a,-dependency-file $(@:.tidy=.d).tmp -MT $@ -MP,--extra-arg=-Xclang=$a) $<
	$(Q)mv $(@:.tidy=.d).tmp $(@:.tidy=.d)
	$(Q)touch $@
# A lint target's .d file keeps its header dependencies, as an object's does,
# and a deleted one reruns the check that writes it. clang-tidy writes it, so
# it names the headers clang-tidy's own compile read. Its driver drops each
# -M option, but not one given as -Xclang=, which goes to the compiler. make
# reads them for lint, or for any build/lint/ target named on the command
# line
ifneq ($(LINTING),)
$(TIDIED): %.tidy: %.d
$(TIDIED:.tidy=.d): ;
-include $(TIDIED:.tidy=.d)
endif

build/lint/asm.ok: $(call region_src,$(ASM_SRC)) build/shckit build/lint/files.txt
	@$(call status,shckit,$(words $(ASM_SRC)) files)
	$(Q)build/shckit check $(call region_src,$(ASM_SRC))
	$(Q)build/shckit lint $(call region_src,$(ASM_SRC))
	$(Q)mkdir -p $(@D) && touch $@

build/lint/tags.ok: $(C_FILES) $(ENGINE_FILES) $(ASM_SRC) $(TABLES) tools/tags.py $(C_TOOLS) \
		$(CONFIG_TOOLS) build/lint/files.txt
	@$(call status,tags,$(words $(call here,$(C_FILES)) $(ENGINE_FILES) $(ASM_SRC)) files)
	$(Q)$(python_cmd) tools/tags.py $(call here,$(C_FILES)) $(ENGINE_FILES) $(ASM_SRC)
	$(Q)mkdir -p $(@D) && touch $@

# tools/guards.py checks an assembly source's tests of REGION too
build/lint/guards.ok: $(C_FILES) $(ENGINE_FILES) $(ASM_SRC) tools/guards.py $(C_TOOLS) build/lint/files.txt
	@$(call status,guards,$(words $(C_FILES) $(ENGINE_FILES) $(ASM_SRC)) files)
	$(Q)$(python_cmd) tools/guards.py $(C_FILES) $(ENGINE_FILES) $(ASM_SRC)
	$(Q)mkdir -p $(@D) && touch $@

# tools/asms.py reads config/asms.txt for the reason each asm statement that
# stands against one of its rules gives
build/lint/asms.ok: $(C_FILES) $(ENGINE_FILES) config/asms.txt tools/asms.py $(C_TOOLS) build/lint/files.txt
	@$(call status,asms,$(words $(C_FILES) $(ENGINE_FILES)) files)
	$(Q)$(python_cmd) tools/asms.py $(C_FILES) $(ENGINE_FILES)
	$(Q)mkdir -p $(@D) && touch $@

# tools/windows.py verifies every guarded turn/place kernel window in src/ and
# modules/ against the shipped matrix window it replaces
build/lint/windows.ok: $(C_FILES) tools/windows.py $(REGION_TOOLS) build/lint/files.txt
	@$(call status,windows,turn windows)
	$(Q)$(python_cmd) tools/windows.py --check
	$(Q)mkdir -p $(@D) && touch $@

# A cached check depends too on the recipe and options this file gives it
build/lint/format.ok build/lint/asm.ok build/lint/tags.ok build/lint/guards.ok build/lint/asms.ok build/lint/windows.ok $(TIDIED): Makefile

.PHONY: all relink shift check offsets dc dc-disc dc-pictures dc-check dc-stubs dc-order native pc play engine-test accept test \
	 progress lint review format clean help unpack stub-bodies stub-includes \
	FORCE
.DELETE_ON_ERROR:
