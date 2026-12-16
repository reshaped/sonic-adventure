# make dc's rules: GCC's objects, each image's link and its checks, make
# dc-disc's disc, make dc-check's sums, and the toolchain and SH4ZAM's files.
# The Makefile reads this file for DC_MK_GOALS alone, and no SHC object
# depends on it

# PINNED_GCC is the toolchain's driver where make builds the toolchain:
# where SH_ELF is tools/sh-elf, its default. SH4ZAM is the files
# tools/SHA256SUMS lists under tools/sh4zam/, which make fetches. FETCHED
# holds their lines as of the last fetch that finished. Where they aren't
# the lines tools/SHA256SUMS gives now, or where tools/sh4zam/ holds a file
# or link they don't list, the fetch is STALE. UNFETCHED is each file that
# is missing or holds another hash than its line's, whatever FETCHED holds,
# so a file put back with other bytes and an older date than FETCHED is one
# too. make fetches those and leaves every other file as it is, date and
# all, so another pin compiles again only what reads a file it changed. Then
# make removes any other file under tools/sh4zam/, before GCC compiles any
# C, so that none stays from another pin or from after the fetch. sha256sum
# prints a line for each file it can read, and a host without it prints
# none, so every file is UNFETCHED there. For make dc, dc-disc, dc-check and
# dc-order, DOWNLOADS takes each of these files that is missing or UNFETCHED
PINNED_GCC := $(filter tools/sh-elf/bin/sh-elf-gcc,$(SH_ELF)/bin/sh-elf-gcc)
sh4zam_sums = awk '$$2 ~ "^tools/sh4zam/"' tools/SHA256SUMS
SH4ZAM     := $(shell awk '$$2 ~ "^tools/sh4zam/" { print $$2 }' tools/SHA256SUMS)
FETCHED    := tools/sh4zam/fetched.txt
# sh4zam_held finds each file and link under tools/sh4zam/ but FETCHED, and
# lists them a line each where no action follows it
sh4zam_held = [ ! -d tools/sh4zam ] || find tools/sh4zam ! -type d ! -path $(FETCHED)
ifneq ($(strip $(file <$(FETCHED))),$(strip $(shell $(sh4zam_sums))))
STALE      := $(FETCHED)
else ifneq ($(filter-out $(SH4ZAM),$(shell $(sh4zam_held))),)
STALE      := $(FETCHED)
endif
UNFETCHED  := $(filter-out $(if $(SH4ZAM),$(shell sha256sum $(SH4ZAM) 2> /dev/null | \
	awk 'NR == FNR { line[$$1 " " $$2]; next } ($$1 " " $$2) in line { print $$2 }' tools/SHA256SUMS -)),$(SH4ZAM))
DOWNLOADS  += $(filter-out $(wildcard $(PINNED_GCC) $(filter-out $(UNFETCHED),$(SH4ZAM))), \
	$(if $(filter dc dc-disc dc-pictures dc-check dc-stubs dc-order,$(MAKECMDGOALS)),$(PINNED_GCC) $(SH4ZAM)))
# The toolchain's sources unpack with tar, one that gzip compressed and four
# that xz did, and build with c++. Where the driver is a download, UNPACKED
# has the host checked for tar, and for gzip where tar runs it, and the check
# here asks for xz where tar runs that. make dc, dc-disc and dc-order check
# each image's content with cmp, and make dc-check builds no content
UNPACKED   += %/sh-elf-gcc
$(call check_host,$(if $(filter %/sh-elf-gcc,$(DOWNLOADS)),$(call unpacker,liblzma,xz) c++) \
	$(if $(filter dc dc-disc dc-pictures dc-order,$(MAKECMDGOALS)),cmp))

# make reads config/gcc.mk, GCC's flags, and config/dreamcast.mk, the
# port's composition, for DC_GOALS alone, so a fault in either stops only a
# run that names one of them. For a goal under tools/sh-elf/ or
# tools/sh4zam/, make reads dc.mk and neither of them
ifneq ($(DC_GOALS),)
include config/gcc.mk config/dreamcast.mk
endif

# The toolchain make builds has a receipt, request.txt, which its recipe
# writes last: the sources, their lines of tools/SHA256SUMS, the host and
# each configure's flags. SH_ELF_REQUEST is the receipt this file's recipe
# writes. The tool stamps hold what the binaries are, and the receipt what
# they were built from and on which host, so make refuses a toolchain whose
# receipt differs, as one copied from a host uname names otherwise does, and
# leaves it in place. It refuses before it refreshes a stamp. A toolchain
# another recipe built can lack a file the stamps hash, as one built without
# link-time optimization lacks lto1 and the linker's plugin, and the refresh
# would stop make on that file and name no remedy
SH_ELF_SOURCES := binutils/binutils-2.47.tar.xz gcc/gcc-16.2.0/gcc-16.2.0.tar.xz gmp/gmp-6.3.0.tar.xz \
	mpc/mpc-1.3.1.tar.gz mpfr/mpfr-4.2.1.tar.xz
# Each configure links the host's zstd where it finds one, and --without-zstd
# has it look for none, so the toolchain's programs need no library the host
# may lack. --enable-deterministic-archives has ar write each member's date,
# owner and group as zero and its mode as 644 unless a command says
# otherwise, and GCC's build archives libgcc.a with that ar, so libgcc.a
# holds no time or user of its build. make dc's C objects carry GCC's
# intermediate code, which its link compiles, as config/gcc.mk's GCC_LTO
# says: --enable-lto has GCC build what writes and compiles that code, lto1
# and the linker's plugin among it, and --enable-plugins has the linker
# load the plugin, and fails binutils' configure on a host where it can't
SH_ELF_BINUTILS := --target=sh-elf --disable-nls --disable-werror --without-zstd --enable-deterministic-archives \
	--enable-plugins
SH_ELF_GCC := --target=sh-elf --enable-languages=c --with-newlib --without-headers --with-endian=little \
	--with-cpu=m4-single-only --disable-multilib --disable-nls --disable-shared --disable-threads --enable-lto \
	--without-isl --without-zstd --disable-libssp --disable-libquadmath --disable-libgomp
# GCC compiles the target's libraries with debugging information, which names
# the directory of each compile. $(call sh_elf_map,CHECKOUT) is the flag that
# has it compile them with -fdebug-prefix-map=CHECKOUT=., which writes . there
# wherever a path opens with CHECKOUT. The configure takes the flag with the
# checkout's path, so libgcc.a holds no path of the host, and is the same
# file wherever the checkout lies. The receipt takes it with the word CURDIR:
# it holds each flag that shapes libgcc.a, and is one text in every checkout
# of a host
sh_elf_map = --with-debug-prefix-map=$1=.
SH_ELF_INPUTS := $(strip $(SH_ELF_SOURCES) $(shell awk '$$2 ~ "^tools/sh-elf.src/"' tools/SHA256SUMS) \
	host $(HOST) binutils $(SH_ELF_BINUTILS) gcc $(SH_ELF_GCC) $(call sh_elf_map,CURDIR))
SH_ELF_REQUEST := clean-region-v1 $(SH_ELF_INPUTS)
ifneq ($(wildcard $(PINNED_GCC)),)
SH_ELF_INSTALLED := $(strip $(file <tools/sh-elf/request.txt))
ifeq ($(SH_ELF_INSTALLED),$(SH_ELF_INPUTS))
# Earlier receipts predate unsetting REGION. Exercise ld's default script
# on a tiny binary input before trusting an otherwise identical install.
ifneq ($(shell tools/sh-elf/bin/sh-elf-ld -EL -e 0 -o /dev/null -b binary tools/sh-elf/request.txt 2>/dev/null && echo ok),ok)
$(error tools/sh-elf: the old linker failed a test link; remove tools/sh-elf, and make builds it again)
endif
else ifneq ($(SH_ELF_INSTALLED),$(SH_ELF_REQUEST))
$(error tools/sh-elf: its request.txt names another build than dc.mk's; remove tools/sh-elf, and make builds it again)
endif
endif

# GCC's stamp holds the hashes of its driver, its C compiler, cc1, and its
# assembler
GCC_ID := build/tools/gcc.id
$(eval $(call stamp,gcc,$(SH_ELF)/bin/sh-elf-gcc,$(SH_ELF)/bin/sh-elf-gcc $(SH_ELF)/libexec/gcc/sh-elf/*/cc1 $(SH_ELF)/bin/sh-elf-as,$(DC_GOALS)))
# The linker, the archiver and libgcc.a take a stamp of their own. So do
# LINK_TIME_TOOLS, the programs of GCC's that only the link runs, for its
# link-time compile: lto1, which compiles the intermediate code make dc's C
# objects carry, lto-wrapper and collect2, through which the driver runs
# lto1 and the linker, and the plugin by which the linker hands GCC that
# code. A change to one rebuilds only each image's content object, the
# archives, the link and make dc-check's sums. GCC's version is part of the
# paths of cc1, of LINK_TIME_TOOLS and of libgcc.a, so the stamps name them
# by a shell glob, and LIBGCC is libgcc.a's. A refresh expands the glob as it
# hashes, once the toolchain is in place, and fails where it matches no
# file. A toolchain built without link-time optimization holds no lto1 and
# no plugin. Where SH_ELF's driver is in place and a program of
# LINK_TIME_TOOLS is not, make stops ahead of the refresh, and names each
# such program and what settles it: for SH_ELF, a GCC configured with
# --enable-lto, and for tools/sh-elf, whose receipt is this file's and
# which has lost the program since, its removal, so that make builds it again
LD_ID  := build/tools/ld.id
LIBGCC := $(SH_ELF)/lib/gcc/sh-elf/*/libgcc.a
LINK_TIME_TOOLS := lto1 lto-wrapper collect2 liblto_plugin.so
ifneq ($(DC_GOALS),)
ifneq ($(wildcard $(SH_ELF)/bin/sh-elf-gcc),)
LINK_TIME_MISSING := $(strip $(foreach t,$(LINK_TIME_TOOLS),$(if $(wildcard $(SH_ELF)/libexec/gcc/sh-elf/*/$t),,$t)))
ifneq ($(LINK_TIME_MISSING),)
$(error $(SH_ELF): its libexec/gcc/sh-elf/*/ holds no $(LINK_TIME_MISSING), which make dc's link-time compile runs; $(if \
	$(PINNED_GCC),remove tools/sh-elf$(comma) and make builds it again,SH_ELF must name a toolchain whose GCC was \
	configured with --enable-lto))
endif
# GCC's version is part of the paths of its own headers, of cc1 and of
# libgcc.a, which the rules name by a glob that takes one version
ifneq ($(word 2,$(wildcard $(SH_ELF)/lib/gcc/sh-elf/*/include)),)
$(error $(SH_ELF): its lib/gcc/sh-elf/ holds more than one version of GCC, $(patsubst $(SH_ELF)/lib/gcc/sh-elf/%/include,%,$(wildcard \
	$(SH_ELF)/lib/gcc/sh-elf/*/include)), and make dc takes a toolchain of one)
endif
endif
endif
$(eval $(call stamp,ld,$(SH_ELF)/bin/sh-elf-gcc,$(SH_ELF)/bin/sh-elf-ld $(SH_ELF)/bin/sh-elf-ar $(LIBGCC) \
	$(LINK_TIME_TOOLS:%=$(SH_ELF)/libexec/gcc/sh-elf/*/%),$(DC_GOALS)))

# make dc's objects lie under build/dc/, each at its source's path. GCC
# compiles each of the tree's C sources but the grafted source's donor,
# whose four functions only SHC's images hold, and each image's content, the
# data of its gen/ ranges. config/dreamcast.mk composes the rest. An entry
# P.src:C of DC_REPLACED compiles C to build/dc/P.o, the object P.src would
# assemble to, so C replaces P.src. An entry P.c:C replaces P.c alike, P.c
# one of ASMCODE's sources, whose functions are inline assembly, or of
# DC_ABSENT's (config/dreamcast.mk). An entry
# IMAGE:C of DC_ADDED compiles C to build/dc/C.o, which IMAGE links after
# its sources'. GNU as assembles each .src file that no entry of DC_REPLACED
# names. No SHC builds C either names
DC_REPLACED_SRC := $(foreach r,$(DC_REPLACED),$(word 1,$(subst :, ,$r)))
DC_REPLACED_OBJ := $(patsubst %.c,build/dc/%.o,$(DC_REPLACED_SRC:%.src=build/dc/%.o))
DC_ADDED_C := $(foreach a,$(DC_ADDED),$(word 2,$(subst :, ,$a)))
DC_ADDED_OBJ := $(DC_ADDED_C:%.c=build/dc/%.o)
DC_PAIRED_OBJ := $(DC_REPLACED_OBJ) $(DC_ADDED_OBJ)
# each object of DC_PAIRED_OBJ and its C, as OBJECT:C
DC_PAIRS := $(join $(DC_REPLACED_OBJ),$(patsubst %,:%,$(foreach r,$(DC_REPLACED),$(word 2,$(subst :, ,$r))))) \
	$(join $(DC_ADDED_OBJ),$(DC_ADDED_C:%=:%))
# $(call gcc_of,OBJECTS) gives the GCC object of each of OBJECTS, which are
# SHC's objects under build/. It leaves out each whose source holds inline
# assembly, which the split's rules build, and each a C of DC_REPLACED's
# compiles to, config/dreamcast.mk's DC_ABSENT
gcc_of   = $(filter-out $(DC_REPLACED_OBJ),$(patsubst build/%.obj,build/dc/%.o,$(filter-out \
	$(INLINE_C:%.c=build/%.obj),$1)))
DC_C_OBJ := $(call gcc_of,$(C_SOURCE_OBJ))
DC_INLINE_OBJ := $(filter-out $(DC_REPLACED_OBJ),$(patsubst %.c,build/dc/%.o,$(filter-out $(DONOR_C),$(INLINE_C))))
DC_ASM_OBJ := $(filter-out $(DC_REPLACED_OBJ),$(ASM_SRC:%.src=build/dc/%.o))
# DC_LTO_OBJ is the objects that carry GCC's intermediate code, under
# config/gcc.mk's GCC_LTO: each C source's and each of DC_PAIRED_OBJ, but
# the object of each source a row of a kernel table names, which keeps its
# own code. The kernels' windows and the warm rows' order are laid for that
# code, and code the link-time compile inlined into a kernel would take it
# past its window. A last or cold row's object keeps its code where the row
# puts it, so that a change to it moves no code ahead of it while it takes
# the same names of the compiled C, as 1ST_READ.BIN's kernel.txt says, and
# a data row's keeps its section. DC_KERNEL_SOURCES is those sources: the
# second field of each row but an over row's and a window row's, which name
# kernels, and a starts row's, which names an output section. A packed row
# names nothing. A row names a source as its image's tables place it, and
# so names the object it compiles to by its path. DC_APART_OBJ, whose
# objects keep their own code too, is the object of each C source
# config/gcc.mk's GCC_APART names: as for GCC_HOT, the C a compile reads,
# whose object is a pair's for the C of DC_PAIRS
DC_KERNEL_SOURCES := $(shell awk '{ sub(/#.*/, "") } NF > 1 && $$1 !~ /^(over|window|starts|packed)$$/ { print $$2 }' \
	/dev/null $(wildcard $(addsuffix /kernel.txt,$(IMAGE_HOMES))))
DC_APART_OBJ := $(filter $(GCC_APART:%.c=build/dc/%.o),$(DC_C_OBJ)) $(foreach p,$(DC_PAIRS),$(if \
	$(filter $(GCC_APART),$(lastword $(subst :, ,$p))),$(firstword $(subst :, ,$p))))
DC_LTO_OBJ := $(filter-out $(addprefix build/dc/,$(addsuffix .o,$(basename $(DC_KERNEL_SOURCES)))) $(DC_APART_OBJ), \
	$(DC_C_OBJ) $(DC_PAIRED_OBJ))
$(DC_LTO_OBJ): private GCCFLAGS += $(GCC_LTO)
# build/dc/rows.txt records DC_KERNEL_SOURCES. No C object but a split
# source's depends on a kernel table, so that an edit to a row compiles no
# other C: a split source's object, as a .src file's, depends on each of
# TABLES, the kernel tables among them. Whether a C object takes GCC_LTO
# follows the tables all the same, so each depends on the record, and
# compiles again once a source joins or leaves the rows: an incremental
# build then holds the objects a clean one would. The Makefile's record
# dates a new file the epoch, so that its first write rebuilds nothing.
# With no record, though, nothing says which rows the objects were compiled
# under, so make writes a missing one itself, dated now, and each C object
# compiles again: a tree with no object loses nothing by it. tools/ld.py
# fails a link on an object that carries the code where a row names it
ifneq ($(DC_GOALS),)
ifeq ($(wildcard build/dc/rows.txt),)
$(shell mkdir -p build/dc)$(file >build/dc/rows.txt,$(sort $(DC_KERNEL_SOURCES)))
else
$(call record,build/dc/rows.txt,$(sort $(DC_KERNEL_SOURCES)))
endif
endif
$(DC_C_OBJ) $(DC_PAIRED_OBJ): build/dc/rows.txt
DC_CONTENT_OBJ := $(GEN_CONF:%=build/dc/gen/%/content.o)
# SH4ZAM's library is its SH-4 back end, source/sh4/, which its headers take
# under -m4-single-only, as config/gcc.mk says. The back end defines each
# function the headers declare out of line under SHZ_BACKEND == SHZ_SH4, but
# shz_version.h's two, which no object calls. The software back end,
# source/sw/, stays out of the library: it calls sqrtf, fabsf, sinf and
# cosf, which the SDK's math.h doesn't declare. DC_SH4ZAM_C_OBJ is the back
# end's C objects, which alone of SH4ZAM's objects write .d files
SH4ZAM_SOURCES := $(filter tools/sh4zam/source/sh4/%,$(SH4ZAM))
DC_SH4ZAM_OBJ := $(patsubst tools/sh4zam/source/%,build/dc/sh4zam/%.o,$(basename $(SH4ZAM_SOURCES)))
DC_SH4ZAM_C_OBJ := $(patsubst tools/sh4zam/source/%.c,build/dc/sh4zam/%.o,$(filter %.c,$(SH4ZAM_SOURCES)))
# Each image's link takes from the archive the members its objects call
DC_SH4ZAM_LIB := build/dc/sh4zam/libsh4zam.a
# engine/dc/divide.s wraps libgcc.a's divisions of 32-bit integers, which
# GCC's code calls, so that a divisor of 0 gives 0, as SHC's runtime gives
# it: each image's link wraps them, as tools/gcclink.py's WRAPPED says. Its
# archive goes to each link after SH4ZAM's and ahead of libgcc.a, and an
# image that divides takes its one member
DC_DIVIDE_OBJ := build/dc/engine/dc/divide.o
DC_DIVIDE_LIB := build/dc/engine/dc/libdivide.a
# AICAFLOW, an AICAflow checkout, has ADX_DecodeSteFloat decode in AICAflow's
# SH-4 assembly (sdk/sofdec/adx_dcda.c; PORTS.md#sh4zam-and-the-runtime).
# The decoder's C and its caller's see AICAFLOW_ADX, and the assembly's
# object, DC_ADX_OBJ, joins the wrappers' in their archive, from which
# 1ST_READ.BIN's link takes it. Without AICAFLOW no command changes, and the
# C decodes
ifneq ($(AICAFLOW),)
DC_ADX_SOURCE := $(AICAFLOW)/driver/sh4/src/adx_sh4.s
DC_ADX_OBJ := build/dc/aicaflow/adx_sh4.o
build/dc/sdk/sofdec/adx_dcda.o build/dc/sdk/sofdec/adx_xpnd.o: private GCCFLAGS += -DAICAFLOW_ADX
# AICAflow also takes the sound processor in place of the SDK's sound
# library (engine/dc/aicaflow/aicaflow_sound.h). The objects named here see
# AICAFLOW_SOUND. The main executable adds AICAflow's library and its layer
# (config/dreamcast.mk's DC_ADDED), which compile under DC_AICAFLOW_FLAGS:
# AICAflow without threads or files, locking the G2 bus once for each run of
# its accesses (the layer's afx_host_g2_lock), its streams reading the sound
# processor's clock once in 64 ms and working it out between from the
# layer's millisecond timer (afx_host_timer_ms_gettime64), its realloc the layer's
# (afx_shinobi_realloc), the layer's math.h and malloc.h ahead of the
# SDK's, and the checkout's headers and sources. The disc's sound driver,
# MASARU.DRV in DISC_DIR (SONICAD/ on Europe's), which the game reads into
# the work area and gives
# sdDrvInit, takes AICAflow's firmware, DC_AICAFLOW_DRIVER
DC_AICAFLOW_FLAGS := -DAFX_HOST_THREADS=0 -DAFX_HOST_G2_LOCK=1 -DAFX_HOST_STREAM_CLOCK_MS=64 -DAFX_NO_FILE_IO -Drealloc=afx_shinobi_realloc \
	-Iengine/dc/aicaflow/include $(addprefix -I$(AICAFLOW)/driver/,host/shim sh4/include include format/include . \
	splash/src splash/generated)
# AICAFLOW_REPORT=1 has the sound's counts on kos-tool's console every few
# seconds, under its GD resident (engine/dc/aicaflow/aicaflow_sound.c)
DC_AICAFLOW_FLAGS += $(if $(filter-out 0,$(AICAFLOW_REPORT)),-DAICAFLOW_REPORT)
# AICAFLOW_SFX_ONLY=1 keeps the streams, the music and the voices, at no
# gain: they run as ever, so the game's timing is its own, and the effects
# are heard alone (engine/dc/aicaflow/mw_afx.c)
DC_AICAFLOW_FLAGS += $(if $(filter-out 0,$(AICAFLOW_SFX_ONLY)),-DAICAFLOW_SFX_ONLY)
DC_AICAFLOW_DRIVER := build/dc/$(DISC_DIR)/MASARU.DRV
# what ADVERTISE, which holds AICAflow's splash, takes of the main
# executable's AICAflow, for tools/spec.py's --imports
DC_AICAFLOW_IMPORTS := engine/dc/aicaflow/imports.txt
# the file holds the firmware and, behind it, the table of QSound's places
# from the disc's own driver, DC_SDK_DRIVER, for engine/dc/aicaflow/fx.c
# (tools/qsound.py)
DC_SDK_DRIVER := build/dc/orig/$(DISC_DIR)/MASARU.DRV
# Tracks can change without the descriptor changing. Read the selected
# image each time, but leave an identical extraction's timestamp alone.
$(DC_SDK_DRIVER): build/gdi FORCE
	@$(call status,gdi,$@)
	$(Q)set -e; mkdir -p $(@D); tmp=$$(mktemp -d build/dc/orig.XXXXXX); trap 'rm -rf "$$tmp"' EXIT; \
		build/gdi extract $(call quoted,$(GDI_IMAGE)) "$$tmp" $(DISC_DIR)/MASARU.DRV; \
		file="$$tmp/$(DISC_DIR)/MASARU.DRV"; cmp -s "$$file" $@ || mv "$$file" $@
$(filter build/dc/engine/dc/aicaflow/%,$(DC_ADDED_OBJ)): private GCCFLAGS += $(DC_AICAFLOW_FLAGS)
# SH4ZAM's splash is ADVERTISE's (engine/dc/aicaflow/sh4zam_splash.c): the
# main executable's object of it, which its kernel table places, holds
# nothing
build/dc/engine/dc/sh4zam_splash.o: private GCCFLAGS += -DSH4ZAM_SPLASH_ABSENT
build/dc/src/main.o build/dc/src/sound/sound.o build/dc/src/system/frame.o \
build/dc/modules/movie/movie.o build/dc/modules/movie/sdk/mwsfd.o \
build/dc/sdk/sofdec/mw_rna.o build/dc/src/progress/demo.o: private GCCFLAGS += -DAICAFLOW_SOUND -I.
endif
# DC_OBJ is every object make dc builds, from the lists DC_OBJ_LISTS names
DC_OBJ_LISTS := DC_C_OBJ DC_PAIRED_OBJ DC_INLINE_OBJ DC_ASM_OBJ DC_CONTENT_OBJ DC_SH4ZAM_OBJ DC_DIVIDE_OBJ \
	DC_ADX_OBJ
DC_OBJ := $(foreach l,$(DC_OBJ_LISTS),$($l))
# Stop on an entry of DC_REPLACED that isn't P.src:C or P.c:C, P.src a
# .src file an image places, P.c one of ASMCODE's or DC_ABSENT's and C a C
# source, and on one of DC_ADDED that isn't IMAGE:C, C a C source. Stop too
# where an added C compiles to another source's object
ifneq ($(DC_GOALS),)
UNREPLACED := $(strip $(foreach r,$(DC_REPLACED),$(if $(and $(filter 2,$(words $(subst :, ,$r))),\
	$(filter $(ASM_SRC) $(ASMCODE) $(DC_ABSENT),$(word 1,$(subst :, ,$r))),$(filter %.c,$(wildcard $(word 2,$(subst :, ,$r))))),,$r)))
ifneq ($(UNREPLACED),)
$(error $(UNREPLACED): an entry of DC_REPLACED, and not P.src:C or P.c:C, P.src a .src file an image places, \
	P.c one of ASMCODE's or DC_ABSENT's and C a C source)
endif
UNADDED := $(strip $(foreach a,$(DC_ADDED),$(if $(and $(filter 2,$(words $(subst :, ,$a))),\
	$(filter %.c,$(wildcard $(word 2,$(subst :, ,$a))))),,$a)))
ifneq ($(UNADDED),)
$(error $(UNADDED): an entry of DC_ADDED, and not IMAGE:C, C a C source)
endif
OVERLAID := $(filter $(DC_C_OBJ) $(DC_INLINE_OBJ) $(ASM_SRC:%.src=build/dc/%.o),$(DC_ADDED_OBJ))
ifneq ($(OVERLAID),)
$(error $(OVERLAID:build/dc/%.o=%.c): DC_ADDED names it, and it compiles to a source's object)
endif
# Stop on an entry of GCC_APART that is no C a compile of DC_C_OBJ's or
# DC_PAIRED_OBJ's reads: it would keep no object out of the link-time compile
UNAPART := $(filter-out $(DC_C_OBJ:build/dc/%.o=%.c) $(foreach p,$(DC_PAIRS),$(lastword $(subst :, ,$p))),$(GCC_APART))
ifneq ($(UNAPART),)
$(error $(UNAPART): GCC_APART names it, and make dc compiles no such C to an object of its link-time compile)
endif
# Stop on an object two of the lists give, as two of SH4ZAM's sources of one
# stem would: make would build it by one rule alone. A replacement's object
# is no such object, since DC_ASM_OBJ leaves it out
TWICE := $(shell printf '%s\n' $(DC_OBJ) | sort | uniq -d)
ifneq ($(TWICE),)
$(error $(foreach o,$(TWICE),$o: two of make dc's rules build it, by $(strip $(foreach l,$(DC_OBJ_LISTS),\
	$(if $(filter $o,$($l)),$l)))))
endif
endif

# $(call shc_image_obj,IMAGE) gives the SHC object of each source IMAGE's
# splits.txt places
shc_image_obj = $(foreach l,$(filter build/$1/%,$(LINKS)),$(call object,$(l:build/%.bin=%)))
# $(call gcc_image_obj,IMAGE) gives IMAGE's GCC objects: one for each source
# its splits.txt places, with its content in place of its gen/ ranges'.
# DC_LINKED is the GCC objects make dc links: every image's, and DC_ADDED's
gcc_image_obj = $(patsubst build/%.obj,build/dc/%.o,$(filter-out $(GEN_OBJ),$(call shc_image_obj,$1))) \
	$(filter build/dc/gen/$1/%,$(DC_CONTENT_OBJ))
DC_LINKED := $(sort $(DC_ADDED_OBJ) $(foreach i,$(sort $(foreach l,$(LINKS),$(call image,$(l:build/%=%)))),\
	$(call gcc_image_obj,$i)))

# $(call gcc_flags,FLAGS) is GCC's flags for a source: GCCFLAGS, then -O0
# where FLAGS, SHC's flags for the source, hold -optimize=0 and config/gcc.mk's
# GCC_IGNORE_SHC_O0 doesn't name the source
gcc_flags = $(GCCFLAGS) $(if $(filter $(GCC_IGNORE_SHC_O0),$<),,$(if $(filter -optimize=0,$1),-O0))
# $(call gcc,INCLUDES,FLAGS,RELEASE[,C]) compiles the source to $@ under
# gcc_flags. INCLUDES is the route's include directories, split by commas,
# which GCC searches as SHC does. FLAGS is SHC's flags for the source. C,
# where given, is the C split from a source with inline assembly, which
# compiles in the source's place and finds its quoted includes in the
# source's directory. A source compiles in one run, and GCC reads and
# computes its floats as config/gcc.mk's GCC_AS_SHC says. An image's
# content alone names RELEASE, the SHC that builds a gen/ range, r32: its
# bytes are the disc's. GCC's preprocessor then writes $@'s .i, which
# tools/floats.py rewrites for RELEASE and the flags of FLAGS it reads,
# -fpu=single, -double=float and -aggressive=2. The pass gives the .i's
# floating constants and static initializers SHC's values. It leaves the
# lines of SH4ZAM's headers, under SH4ZAM_INCLUDE, as they are. GCC then
# compiles the .i. GCC runs in the C locale with plain diagnostics, so its
# log reads the same on any host. It writes the .d file as a .tmp, which
# replaces the last one once the compile passes, so make reads the last
# whole one after a compile that fails. The .i goes last, once the .d file
# is in place, so it stays for a compile that fails
gcc = mkdir -p $(@D) && (LC_ALL=C $(SH_ELF)/bin/sh-elf-gcc $(call gcc_flags,$2) $(if $4,-iquote $(<D)) \
	$(addprefix -I,$(subst $(comma), ,$1)) -fdiagnostics-plain-output -MD -MP -MT $@ -MF $(@:.o=.d).tmp $(if $3,-E \
	$(or $4,$<) > $(@:.o=.i) && $(python_cmd) tools/floats.py \
	$(strip --shc $3 $(filter -fpu=single -double=float -aggressive=2,$2)) \
	--system $(SH4ZAM_INCLUDE) $(@:.o=.i) && LC_ALL=C $(SH_ELF)/bin/sh-elf-gcc $(call gcc_flags,$2) \
	-fdiagnostics-plain-output -c -o $@ $(@:.o=.i),-c -o $@ $(or $4,$<))) $(gcc_quiet) && \
	mv $(@:.o=.d).tmp $(@:.o=.d) && rm -f $(@:.o=.i)
# Keep GCC's output in $@.log, and print it and fail on a nonzero status,
# which GCC_WARNINGS' -Werror gives each warning
gcc_quiet = > $@.log 2>&1 || (cat $@.log; false)
# GCC searches the directories CPATH and C_INCLUDE_PATH name as it searches
# an -I's, -nostdinc or not, so a header there could change an object whose
# command is as it was. No recipe of a run that reads this file takes
# either, so neither reaches a compile here, nor libgcc.a's in the
# toolchain's build
unexport CPATH C_INCLUDE_PATH

# The root, searched last, lets a source of DC_PAIRED_OBJ's name a header by
# its path from the root, as it names engine/dc/njsprite.h and
# sdk/ninja/njkamui.h
DC_INC    := sdk/include,src,.
# Movie SDK and SDK_ASMCODE_C members with inline assembly see the SDK's
# headers under GCC too, as under SHC
$(patsubst %.c,build/dc/%.o,$(filter $(MOVIE_SDK) $(SDK_ASMCODE_C),$(ASMCODE))): ASMCODE_INC := $(SDK_INC)

# make dc builds every GCC object, and links the images
dc: $(DC_OBJ) build/dc/manifest.txt

# build/dc/pairs.txt records DC_PAIRS. make rewrites it as it reads dc.mk,
# where it is missing or differs, and only then. An object of DC_PAIRED_OBJ's
# rule names its C alone, and DC_ASM_OBJ's and the split's name P.src or P.c
# alone. So once an entry of DC_REPLACED joins or leaves, or names another C,
# build/dc/P.o would look up to date by the rule that builds it now. Each
# object of those rules depends on the record too, and builds again once the
# record changes. A moved object's .d file can name a source that is gone,
# which make can't remake, so make removes it. With no record, every object of
# DC_PAIRED_OBJ's counts as moved
ifneq ($(DC_GOALS),)
DC_KEPT := $(if $(wildcard build/dc/pairs.txt),$(sort $(file <build/dc/pairs.txt)),none)
ifneq ($(DC_KEPT),$(sort $(DC_PAIRS)))
DC_MOVED := $(filter build/dc/%.o,$(foreach p,$(filter-out $(DC_KEPT),$(DC_PAIRS)) \
	$(filter-out $(DC_PAIRS),$(DC_KEPT)),$(firstword $(subst :, ,$p))))
$(shell mkdir -p build/dc && rm -f $(DC_MOVED:.o=.d) && echo $(sort $(DC_PAIRS)) > build/dc/pairs.txt.tmp && \
	mv build/dc/pairs.txt.tmp build/dc/pairs.txt)
ifneq ($(.SHELLSTATUS),0)
$(error build/dc/pairs.txt: make can't remove a moved object's .d file or write the record)
endif
endif
$(DC_PAIRED_OBJ) $(DC_ASM_OBJ) $(DC_INLINE_OBJ): build/dc/pairs.txt
endif
# DC_COMPILED is the objects GCC compiles, each from C. Each depends on its
# .d file, which keeps its header dependencies, as an SHC object's does, and
# build/dc/headers.txt holds DC_HEADERS, the headers of the engine's
# directories a compile here searches, engine/include/, engine/sa1/,
# engine/dc/ and engine/dc/sa1/, as build/headers.txt holds those under ROOTS.
# build/dc/sh4zam/headers.txt holds the headers the pin lists under
# SH4ZAM_INCLUDE, which every compile searches too: one a pin adds can come
# ahead of the file an #include found, which no .d file then names
DC_COMPILED := $(DC_C_OBJ) $(DC_PAIRED_OBJ) $(DC_INLINE_OBJ) $(DC_CONTENT_OBJ) $(DC_SH4ZAM_C_OBJ)
$(DC_COMPILED): %.o: %.d
$(DC_COMPILED:.o=.d): ;
-include $(DC_COMPILED:.o=.d)
DC_HEADERS := $(sort $(wildcard engine/include/*.h engine/sa1/*.h engine/dc/*.h engine/dc/sa1/*.h))
ifneq ($(DC_GOALS),)
$(call record,build/dc/headers.txt,$(DC_HEADERS))
$(call record,build/dc/sh4zam/headers.txt,$(sort $(filter $(SH4ZAM_INCLUDE)/%,$(SH4ZAM))))
endif
$(DC_COMPILED): build/headers.txt build/dc/headers.txt build/dc/sh4zam/headers.txt

# Each target below that make dc builds by a recipe of this file's depends
# on the record of its command, $@.cmd, which the Makefile's recorded keeps:
# each GCC object, the archives, the census, the import check, the link, the
# check of the tables of offsets, and make dc-check's sums and compressions.
# Its rule names the record by dc_recorded, and its recipe runs the variable
# the record holds the text of. So a target builds again where its command
# changes, as where GCC's flags for an object change, or the include
# directories or the flags of SHC's its compile reads, or a macro its recipe
# runs, or what config/dreamcast.mk gives the census or the link. An edit to
# the Makefile, compilers.mk, dc.mk, config/gcc.mk or
# config/dreamcast.mk that changes no command, as a comment doesn't, builds
# nothing again. dc_recorded keeps no record where make reads this file for a
# goal under tools/sh-elf/ or tools/sh4zam/ alone: config/gcc.mk and
# config/dreamcast.mk, which give the commands, go unread there. make 4.3
# works out every target's prerequisites as it starts, and make 4.4 each
# target's as it comes to it, so make makes the records' directories as it
# reads this file, below. make dc-check alone builds none of DC_UNCHECKED,
# so it keeps none of their records, and makes no directory for one
.SECONDEXPANSION:
dc_recorded = $(if $(DC_GOALS),$(if $(DC_LINKING)$(filter-out $(DC_UNCHECKED),$@),$(call recorded,$1,$2)))
# A content object, whose .i the float pass reads, depends on the Makefile's
# FLOATS too: the pass, its modules and the modules they import
$(DC_CONTENT_OBJ): $(FLOATS)

# GCC compiles each C source with its route's include directories, flags and
# release. Each waits for SH4ZAM's files, whose headers the non-matching code
# includes
dc_game    = $(call gcc,$(GAME_INC),$(GAME))
dc_sdk     = $(call gcc,$(SDK_INC),$(SDK))
dc_runtime = $(call gcc,$(RUNTIME_INC),$(RUNTIME))
dc_patched = $(call gcc,$(PATCHED_INC),$(SDK))
dc_r26_sdk = $(call gcc,$(R26_SDK_INC),$(SDK))
dc_gd      = $(call gcc,$(GD_INC),$(SDK))

$(call gcc_of,$(GAME_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_game) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_game)

$(call gcc_of,$(SDK_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_sdk) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_sdk)

$(call gcc_of,$(RUNTIME_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_runtime) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_runtime)

$(call gcc_of,$(PATCHED_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_patched) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_patched)

$(call gcc_of,$(R26_SDK_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_r26_sdk) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_r26_sdk)

$(call gcc_of,$(GD_OBJ)): build/dc/%.o: %.c $(GCC_ID) $$(call dc_recorded,$$*.c,dc_gd) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_gd)

# No SHC builds a source of DC_PAIRED_OBJ's, so it takes none of SHC's flags
# and no release
dc_paired = $(call gcc,$(DC_INC))
define dc_object
$1: $2 $$(GCC_ID) $$$$(call dc_recorded,$2,dc_paired) | $$(FETCHED)
	@$$(call status,gcc,$$<)
	$$(Q)$$(dc_paired)
endef
$(foreach p,$(DC_PAIRS),$(eval $(call dc_object,$(firstword $(subst :, ,$p)),$(lastword $(subst :, ,$p)))))

# SH4ZAM's C compiles under GCC_SH4ZAM_FLAGS, which config/gcc.mk gives its
# objects, and with no release. It takes assert.h, math.h and string.h from
# the SDK's headers: a freestanding GCC has none of them. Each of SH4ZAM's
# objects takes a rule by its source's language. A pattern's rule would have
# make work out the prerequisites of the rule for the other language too,
# and keep that rule's command in the object's record
dc_sh4zam = $(call gcc,sdk/include)
$(DC_SH4ZAM_C_OBJ): build/dc/sh4zam/%.o: tools/sh4zam/source/%.c $(GCC_ID) \
		$$(call dc_recorded,tools/sh4zam/source/$$*.c,dc_sh4zam) | $(FETCHED)
	@$(call status,gcc,$<)
	$(Q)$(dc_sh4zam)

# GNU as assembles SH4ZAM's assembly as it is, little-endian under GAS_CHECKS,
# not GASFLAGS. It pads each section to its alignment, which GASFLAGS'
# --no-pad-sections would not: make dc's 1ST_READ.BIN and LOADER.BIN, whose
# memcpy copies a large block by shz_memcpy, hold the 15 NOPs, 30 bytes, that
# pad .text._shz_memcpy128_sh4_ to a multiple of 32.
# The assembly includes no file, so it waits for no fetch but its own
dc_sh4zam_as = mkdir -p $(@D) && $(SH_ELF)/bin/sh-elf-as $(GAS_CHECKS) --little -o $@ $<
$(filter-out $(DC_SH4ZAM_C_OBJ),$(DC_SH4ZAM_OBJ)): build/dc/sh4zam/%.o: tools/sh4zam/source/%.s $(GCC_ID) \
		$$(call dc_recorded,tools/sh4zam/source/$$*.s,dc_sh4zam_as)
	@$(call status,gas,$<)
	$(Q)$(dc_sh4zam_as)

# make removes the archive before each write, so it holds no member another
# pin left. ar's D records no dates or user ids, so the same objects make the
# same archive. Its members' inventory writes it again when a pin drops one
ifneq ($(DC_GOALS),)
$(call record,build/dc/sh4zam/members.txt,$(sort $(DC_SH4ZAM_OBJ)))
endif
dc_archive = mkdir -p $(@D) && rm -f $@ && $(SH_ELF)/bin/sh-elf-ar rcsD $@ $(DC_SH4ZAM_OBJ)
$(DC_SH4ZAM_LIB): $(DC_SH4ZAM_OBJ) build/dc/sh4zam/members.txt $(LD_ID) \
		$$(call dc_recorded,build/dc/sh4zam/members.txt,dc_archive)
	@$(call status,ar,$@)
	$(Q)$(dc_archive)

# GNU as assembles the wrappers as it does SH4ZAM's assembly, and the
# archive holds their object, and with AICAFLOW the ADX kernel's
$(DC_DIVIDE_OBJ): build/dc/%.o: %.s $(GCC_ID) $$(call dc_recorded,$$*.s,dc_sh4zam_as)
	@$(call status,gas,$<)
	$(Q)$(dc_sh4zam_as)
ifneq ($(AICAFLOW),)
$(DC_ADX_OBJ): $(DC_ADX_SOURCE) $(GCC_ID) $$(call dc_recorded,$(DC_ADX_SOURCE),dc_sh4zam_as)
	@$(call status,gas,$<)
	$(Q)$(dc_sh4zam_as)
# the disc's driver, whose record names the checkout's firmware, so another
# AICAFLOW builds it again
dc_qsound = mkdir -p $(@D) && $(python_cmd) tools/qsound.py $< $(DC_SDK_DRIVER) $@
$(DC_AICAFLOW_DRIVER): $(AICAFLOW)/firmware/aicaflow.drv $(DC_SDK_DRIVER) tools/qsound.py tools/tool.py \
		$$(call dc_recorded,$(AICAFLOW)/firmware/aicaflow.drv,dc_qsound)
	@$(call status,qsound,$@)
	$(Q)$(dc_qsound)
endif
dc_divide_archive = mkdir -p $(@D) && rm -f $@ && $(SH_ELF)/bin/sh-elf-ar rcsD $@ $(DC_DIVIDE_OBJ)$(DC_ADX_OBJ:%= %)
$(DC_DIVIDE_LIB): $(DC_DIVIDE_OBJ) $(DC_ADX_OBJ) $(LD_ID) $$(call dc_recorded,$(DC_DIVIDE_OBJ),dc_divide_archive)
	@$(call status,ar,$@)
	$(Q)$(dc_divide_archive)

# Two checks read a .src file before build/shckit translates it for GNU as.
# tools/tags.py --abi refuses a function tagged @asm abi whose name the
# object's CONTRACTS lacks. tools/floats.py --assembly refuses an .FDATA.S
# constant that asmsh and GNU as can read as two floats, as
# tools/float_asm.py says
define dc_assemble
$(Q)mkdir -p $(@D)
$(Q)$(python_cmd) tools/tags.py --abi $(CONTRACTS:%=--contract %) $<
$(Q)$(python_cmd) tools/floats.py --assembly $<
$(Q)build/shckit translate -o build/dc/$*.s $(call region_src,$<)
$(Q)$(SH_ELF)/bin/sh-elf-as $(GASFLAGS) -o $@ build/dc/$*.s
endef
$(DC_ASM_OBJ): build/dc/%.o: %.src $$(call region_src,$$*.src) build/shckit tools/tags.py $(FLOATS) \
		$(CONFIG_TOOLS) $(TABLES) $(GCC_ID) $$(call dc_recorded,$$*.src,dc_assemble)
	@$(call status,gas,$<)
	$(dc_assemble)

# A source with inline assembly passes the same checks. tools/inline.py
# splits it into C and the text of its inline assembly, which build/shckit
# translates for the C's file-scope asm to include. Where every block lies on
# the matching side of a guard, the text is empty. shckit refuses an empty text,
# so the split translates none, and the C includes none
split = mkdir -p $(@D) && $(python_cmd) tools/tags.py --abi $(CONTRACTS:%=--contract %) $< && \
	$(python_cmd) tools/inline.py $< build/dc/$*.c build/dc/$*_inline.src && \
	$(python_cmd) tools/floats.py --assembly build/dc/$*_inline.src && \
	if [ -s build/dc/$*_inline.src ]; then build/shckit translate -o build/dc/$*_inline.s build/dc/$*_inline.src; \
	else rm -f build/dc/$*_inline.s; fi
SPLIT_NEEDS := tools/inline.py $(FLOATS) tools/tags.py $(CONFIG_TOOLS) \
	$(TABLES) build/shckit $(GCC_ID)

define dc_asmcode_split
$(Q)$(split)
$(Q)$(call gcc,$(ASMCODE_INC),$(SDK),,build/dc/$*.c)
endef
$(filter-out $(DC_REPLACED_OBJ),$(ASMCODE:%.c=build/dc/%.o)): build/dc/%.o: %.c $(SPLIT_NEEDS) \
		$$(call dc_recorded,$$*.c,dc_asmcode_split) | $(FETCHED)
	@$(call status,gcc,$< (split))
	$(dc_asmcode_split)

define dc_game_asmcode_split
$(Q)$(split)
$(Q)$(call gcc,$(GAME_INC),$(GAME),,build/dc/$*.c)
endef
$(filter-out $(DC_REPLACED_OBJ),$(GAME_ASMCODE_C:%.c=build/dc/%.o)): build/dc/%.o: %.c $(SPLIT_NEEDS) \
		$$(call dc_recorded,$$*.c,dc_game_asmcode_split) | $(FETCHED)
	@$(call status,gcc,$< (split))
	$(dc_game_asmcode_split)

define dc_patched_split
$(Q)$(split)
$(Q)$(call gcc,$(PATCHED_INC),$(SDK),,build/dc/$*.c)
endef
$(patsubst %.c,build/dc/%.o,$(filter $(INLINE_C),$(PATCHED_C))): build/dc/%.o: %.c $(SPLIT_NEEDS) \
		$$(call dc_recorded,$$*.c,dc_patched_split) | $(FETCHED)
	@$(call status,gcc,$< (split))
	$(dc_patched_split)

define dc_grafted_split
$(Q)$(split)
$(Q)$(call gcc,$(SDK_INC),$(SDK),,build/dc/$*.c)
endef
$(patsubst %.c,build/dc/%.o,$(filter $(INLINE_C),$(GRAFTED_C))): build/dc/%.o: %.c $(SPLIT_NEEDS) \
		$$(call dc_recorded,$$*.c,dc_grafted_split) | $(FETCHED)
	@$(call status,gcc,$< (split))
	$(dc_grafted_split)

# An empty recipe lets a split C go missing, though its object's .d file names
# it: the object then splits its source again
$(DC_INLINE_OBJ:.o=.c): ;

# GCC compiles an image's content under the game's flags, and the float pass
# reads its constants as the region's game release reads a gen/ range's C. GNU
# ld then links it as
# content.ld says: each name it defines, and each it uses from elsewhere, at
# its address in the image. cmp holds the link's bytes to content.bin, the
# image's. The content writes each pointer into RAM as a name, which the link
# resolves, so the check holds those pointers too
dc_content_ld = $(SH_ELF)/bin/sh-elf-ld -m shlelf --orphan-handling=error --fatal-warnings --oformat=binary \
	-T build/$*/content.ld -o $(@:.o=.bin) $@ > $(@:.o=.bin).log 2>&1 || (cat $(@:.o=.bin).log; false)
dc_content_cmp = cmp -s $(@:.o=.bin) build/$*/content.bin || \
	(echo "$@: linked at the disc's addresses, it differs from build/$*/content.bin"; false)
define dc_content
$(Q)$(call gcc,$(GEN_INC),$(GAME),$(if $(filter V51R03,$(GAME_RELEASE)),v51r03,r32))
$(Q)$(dc_content_ld)
$(Q)$(dc_content_cmp)
endef
$(DC_CONTENT_OBJ): build/dc/%/content.o: build/%/content.c $(GCC_ID) $(LD_ID) \
		$$(call dc_recorded,build/$$*/content.c,dc_content) | $(FETCHED)
	@$(call status,gcc,build/$*/content.c)
	$(dc_content)

# MEMORY_SOURCES is the sources tools/memory.py reads, as its SOURCES lists
# them. The link depends on each, so a change to one links again, and a
# missing one stops make even where the manifest is current
MEMORY_SOURCES := $(if $(DC_GOALS),$(call from_tools,__import__("memory").SOURCES))
# DC_PUBLISHED is what the link writes before the manifest: each image's
# final ELF, and its file under build/dc/ at its original's path, with a .PRS
# file's image beside it as a .BIN. An empty recipe lets a published file go
# missing without stopping make. The manifest depends on each, so the link
# then runs again. Named as a goal, one would make nothing and pass, so make
# stops and names the goal that links it
DC_PUBLISHED := $(if $(DC_GOALS),$(call from_tools,(each for name, path in images.files().items() \
	for each in (f"build/dc/link/{name}/final.elf", f"build/dc/{path}", \
	*([f"build/dc/{path[:-4]}.BIN"] if path.endswith(".PRS") else [])))))
$(DC_PUBLISHED): ;
ifneq ($(filter $(DC_PUBLISHED),$(MAKECMDGOALS)),)
$(error $(filter $(DC_PUBLISHED),$(MAKECMDGOALS)): make dc's link writes it, and no rule of its own; run make dc)
endif
# $(call dc_spec,DIR) plans make dc's link: tools/spec.py writes DIR/spec.txt,
# and each name nothing binds to DIR/unbound.txt. It takes
# config/dreamcast.mk's DC_STARTS as --starts, where that names any. Each
# image searches SH4ZAM's archive, then the division's
dc_spec = SH_ELF=$(SH_ELF) $(python_cmd) tools/spec.py --archive $(DC_SH4ZAM_LIB) --archive $(DC_DIVIDE_LIB)$(if \
	$(DC_ADDED), $(subst :, build/dc/,$(DC_ADDED:%.c=--add %.o)))$(if \
	$(DC_STARTS), --starts $(DC_STARTS))$(DC_AICAFLOW_IMPORTS:%= --imports %) --list $1/unbound.txt $1/spec.txt
# make dc's link. tools/spec.py plans it, writing the spec by which
# tools/ld.py links each image. The link-time compile's flags reach it as
# one word, --lto=FLAGS, so that a FLAGS of one flag is no option of
# ld.py's own. tools/verify.py checks the final links.
# Then tools/publish.py writes the images' files, and the manifest
# last. The link waits for the census and the import check, so a disc comes
# only from a link both passed. The manifest doesn't depend on either check's
# date, so a check that runs again and passes links nothing again. The link
# first removes the manifest and the disc made from it, so a link that fails
# or stops leaves neither. A check or an object that fails before the link
# leaves both as they were, and make's status says the run failed
#
# QUICK=1 on the command line leaves the census, the import check and
# tools/verify.py out, for a build to try a change with. The recipe is then
# another, so the next make dc without it links and checks again
DC_QUICK := $(if $(filter command line,$(origin QUICK)),$(filter-out 0,$(QUICK)))
define dc_link
$(Q)rm -rf $@ build/dc/disc build/dc/disc.partial
$(Q)mkdir -p build/dc/link
$(Q)$(call dc_spec,build/dc/link)
$(Q)SH_ELF=$(SH_ELF) $(python_cmd) tools/ld.py --lto='$(GCC_LTO_LINK)' build/dc/link/spec.txt build/dc/link
$(Q)$(if $(DC_QUICK),:,SH_ELF=$(SH_ELF) $(python_cmd) tools/verify.py --abi='$(GCC_ABI)' build/dc/link/spec.txt build/dc/link)
$(Q)SH_ELF=$(SH_ELF) $(python_cmd) tools/publish.py build/dc/link/spec.txt build/dc/link $@
endef
build/dc/manifest.txt: $(DC_LINKED) $(DC_SH4ZAM_LIB) $(DC_DIVIDE_LIB) $(MEMORY_SOURCES) $(DC_PUBLISHED) \
		config/imports.txt $(DC_AICAFLOW_IMPORTS) config/declarations.txt $(TABLES) tools/spec.py tools/ld.py \
		tools/verify.py \
		tools/decls.py tools/dwarf.py tools/publish.py tools/manifest.py tools/gcclink.py tools/elf.py \
		$(MEMORY_TOOLS) build/prskit $(LD_ID) $$(call dc_recorded,config/imports.txt,dc_link) | \
		$(if $(DC_QUICK),,build/dc/census.ok build/dc/imports.ok)
	@$(call status,link,build/dc/link)
	$(dc_link)

# make dc-order writes 1ST_READ.BIN's order.txt, the record of where each
# of the kernel table's warm rows lies, which make dc's link lays the rows
# by and holds itself to, for the objects as they are built. It moves no
# warm row that fits where the record has it, and gives a row that fits no
# longer, or a new one, a place, and writes the table's warm rows in their
# places' order. With SEARCH=1 it searches the whole block too, and writes
# what it finds where that costs less, which moves every row and is a
# change to measure. With PACK=1 it lays the rows in the table's order
# with no byte free among them, which frees the most room in the image,
# moves each row after the first free byte, and is a change to measure
# too. Only the command line's SEARCH and PACK ask for these, so that none
# in the environment moves a row. It plans the link as make dc does,
# into a spec of its own, by which tools/order.py links the layout pass it
# reads, so it needs no link of make dc's, which a record out of date
# fails. It checks nothing: the make dc that follows links by the tables
# it wrote
DC_SEARCH := $(if $(filter command line,$(origin SEARCH)),$(if $(filter-out 0,$(SEARCH)), --search))
DC_PACK   := $(if $(filter command line,$(origin PACK)),$(if $(filter-out 0,$(PACK)), --pack))
dc-order: $(DC_LINKED) $(DC_SH4ZAM_LIB) $(DC_DIVIDE_LIB)
	@$(call status,order,$(call image_dir,1st_read)/kernel.txt)
	$(Q)mkdir -p build/dc/order
	$(Q)$(call dc_spec,build/dc/order)
	$(Q)SH_ELF=$(SH_ELF) $(python_cmd) tools/order.py$(DC_SEARCH)$(DC_PACK) build/dc/order/spec.txt build/dc/order

# make dc-disc builds its disc from the one .gdi in orig/, the Makefile's
# GDI_IMAGE, and its tracks
ifneq ($(filter dc-disc dc-pictures,$(MAKECMDGOALS)),)
ifneq ($(FOUND),1)
$(error dc-disc needs the disc's .gdi and its tracks in orig/, and orig/ holds $(FOUND) .gdi files)
endif
endif
# the files of the disc that are no image's, as tools/disc.py's --file
# takes them: with AICAFLOW, the sound driver
DC_DISC_FILES = $(DC_AICAFLOW_DRIVER:%= --file $(DISC_DIR)/MASARU.DRV %)
dc-disc: build/dc/manifest.txt build/gdi $(DC_AICAFLOW_DRIVER)
	@$(call status,disc,build/dc/disc)
	$(Q)rm -rf build/dc/disc build/dc/disc.partial
	$(Q)$(python_cmd) tools/disc.py $(call quoted,$(GDI_IMAGE)) build/dc/manifest.txt build/dc/disc$(DC_DISC_FILES)

# The census check. The link lays out 1ST_READ.BIN anew, so it waits for the
# check. Its first pass, census.py --generated --disc, reads each decoded
# motion file and the files 1ST_READ.BIN's SHC build reads. CENSUSED stands
# for those files. For each source 1ST_READ.BIN's splits.txt places, which
# FIRST_READ_OBJ names by its SHC object, it holds a .src file itself; a C
# source's reads, which depend on the source and on each file it includes;
# a gen/ range's C; and a body source's bodies.txt, which stands for the
# bodies make writes from the disc. The check's --dc pass reads every image's
# non-matching build, so the check waits for each object the link takes.
# That pass reads the C sources' reads too, to tell which rows of census.txt
# the first pass counts, and counts the others. The check can't run without
# census.txt, which it names, so a deleted census.txt stops make
MOTION_DECODED := $(patsubst $(DISC_DIR)/%.PRS,build/gen/img/%.BIN,$(MOTIONS))
FIRST_READ_OBJ := $(call shc_image_obj,1st_read)
CENSUSED := $(filter $(ASM_SRC),$(FIRST_READ_OBJ:build/%.obj=%.src)) \
	$(filter $(READS),$(FIRST_READ_OBJ:build/%.obj=build/reads/%.d)) \
	$(patsubst %.obj,%.c,$(filter $(GEN_OBJ),$(FIRST_READ_OBJ))) \
	$(patsubst %.c,build/gen/%/bodies.txt,$(filter $(BODY_C),$(FIRST_READ_OBJ:build/%.obj=%.c)))
# $(dc_composed) gives a check DC_REPLACED's entries as --replace P C, and
# DC_ADDED's as --add IMAGE C
dc_composed = $(if $(DC_REPLACED), $(subst :, ,$(DC_REPLACED:%=--replace %)))$(if \
	$(DC_ADDED), $(subst :, ,$(DC_ADDED:%=--add %)))
define dc_census
$(Q)$(python_cmd) tools/census.py --generated --disc
$(Q)$(python_cmd) tools/census.py --dc$(dc_composed)
$(Q)mkdir -p $(@D) && touch $@
endef
build/dc/census.ok: $(CENSUSED) $(MOTION_DECODED) $(DC_LINKED) $(call image_dir,1st_read)/census.txt $(TABLES) \
		tools/census.py tools/content.py tools/stages.py tools/memory.py tools/bodies.py $(DATA_TOOLS) tools/gcclink.py tools/elf.py \
		$$(call dc_recorded,$(call image_dir,1st_read)/census.txt,dc_census)
	@$(call status,census,$(call image_dir,1st_read)/census.txt)
	$(dc_census)

# The import check. SHC's build links each of 1ST_READ.BIN's imports at the
# address its image's symbols.txt gives. make dc's link binds each by name
# instead, so tools/imports.py --uses holds each use of an import in
# 1ST_READ.BIN's C to the images its stages read, and each import's address to
# a row of its image's splits.txt. It reads the tables and C alone, so it
# needs neither the disc nor SHC and waits for no object, and make dc-check
# runs it as make dc does. The check's other half, tools/imports.py
# --definitions, which holds each import to its definition in an object SHC or
# asmsh writes, is make check's. The rule names what --uses reads: every C
# file under ROOTS, 1ST_READ.BIN's sources and what they include among them,
# the C of DC_PAIRS, which DC_REPLACED and DC_ADDED give make dc, DC_HEADERS,
# the engine's headers, which that C includes, as engine/dc/sa1/sprite.c
# includes engine/dc/sa1/sprite.h, and the engine's C a source includes,
# engine/dc/sa1/'s, as src/draw/model.c includes engine/dc/sa1/model.c
# through -Iengine/dc, a directory the check searches too. A file the check
# came to read from elsewhere would need naming here. A header that joins or
# leaves can change the file an #include finds, so the rule names the
# headers' two inventories. The C of an entry that joins DC_PAIRS is older
# than the last check, so the rule names build/dc/pairs.txt, which is not,
# and it names the record of the check's command, to which
# config/dreamcast.mk gives its operands
define dc_imports
$(Q)$(python_cmd) tools/imports.py --uses$(dc_composed)
$(Q)mkdir -p $(@D) && touch $@
endef
build/dc/imports.ok: $(C_FILES) $(foreach p,$(DC_PAIRS),$(lastword $(subst :, ,$p))) $(DC_HEADERS) \
		$(wildcard engine/dc/sa1/*.c) \
		build/headers.txt build/dc/headers.txt build/dc/pairs.txt $(TABLES) \
		tools/imports.py $(CONFIG_TOOLS) tools/stages.py $(C_TOOLS) tools/shc_object.py \
		tools/bodies.py $$(call dc_recorded,build/dc/pairs.txt,dc_imports)
	@$(call status,import,$(call image_dir,1st_read)/imports.txt)
	$(dc_imports)

# A body source's GCC object, one of DC_BODY_OBJ, waits for its bodies, as
# its SHC object does. The Makefile's rule writes them from the disc by the
# source's table of offsets and its reads, so they need no SHC
DC_BODY_OBJ := $(BODY_C:%.c=build/dc/%.o)
# CI can compile these sources against the matching build's placeholder
# initializers too. Only dc-stubs uses these paths. Each command
# records the include path, so the next disc build recompiles the source
# against build/gen even when the disc files are older than its stub.
ifneq ($(filter dc-stubs,$(DC_GOALS)),)
# The port appends elements to two arrays. Their includes must end
# with a complete element and a comma. Keep the matching stubs intact.
DC_APPEND := build/dc/check/events
$(call record,$(DC_APPEND)/ev0003/script/ev0003_flight.inc,{0}$(comma))
$(call record,$(DC_APPEND)/shared/orbs/event_orbs_glow_normals.inc,{0}$(comma))
$(DC_BODY_OBJ): private GAME_INC := $(DC_APPEND),$(STUB_INC)
$(DC_BODY_OBJ): private SDK_INC := $(SDK_STUB_INC)
$(DC_BODY_OBJ): private GD_INC := $(GD_STUB_INC)
DC_SDK_SPLIT := $(filter $(MOVIE_SDK) $(SDK_ASMCODE_C),$(ASMCODE))
$(filter $(DC_BODY_OBJ),$(DC_SDK_SPLIT:%.c=build/dc/%.o)): private ASMCODE_INC := $(SDK_STUB_INC)
$(DC_BODY_OBJ): | stub-includes
DC_STUB_OBJ := $(DC_BODY_OBJ)
$(shell mkdir -p build/dc/check $(sort $(dir $(DC_STUB_OBJ))))
dc-stubs: dc-check $(DC_STUB_OBJ)
else
$(DC_BODY_OBJ): build/dc/%.o: build/gen/%/bodies.txt
endif

# make dc-check builds make dc's objects that need no disc, so a host with
# none builds them, and sums them, so two hosts can compare what they built.
# DC_CHECKED is its objects: each of DC_OBJ but a body source's, which waits
# for its bodies, and an image's content, whose C the disc's data gives. The
# Makefile makes an object wait for the disc for make dc, dc-disc and dc-order,
# not for dc-check. The check archives SH4ZAM's objects and the division's
# wrappers too, and writes the Makefile's READS, each source's reads, which
# need no disc. It then runs the census check's first pass without
# --generated and --disc, which reads 1ST_READ.BIN's sources, the files
# their reads name and its tables, and nothing make writes from the disc.
# The pass is a line of the goal's recipe, as splice.py --check is of make
# check's, so it runs each time. The check links no image, and doesn't run
# the census check's --dc pass. It waits for the import check, which needs
# neither the disc nor SHC, and names it ahead of the sums, so that make
# runs it as the build starts, not once every object is built
DC_CHECKED := $(filter-out $(DC_BODY_OBJ) $(DC_CONTENT_OBJ),$(DC_OBJ))
# DC_UNCHECKED is what make dc builds and make dc-check doesn't: the objects
# of the body sources and of the contents, the census and the link.
# DC_LINKING leaves out the two disc-free checks. Make needs a directory
# for each target whose command it records, including the extra objects
# for dc-stubs. Only DC_CHECKED goes into the sums.
DC_UNCHECKED := $(filter-out $(DC_CHECKED) $(DC_STUB_OBJ),$(DC_OBJ)) build/dc/census.ok build/dc/manifest.txt
DC_LINKING := $(filter-out dc-check dc-stubs,$(DC_GOALS))
ifneq ($(DC_GOALS),)
$(shell mkdir -p $(sort $(dir $(if $(DC_LINKING),$(DC_OBJ),$(DC_CHECKED)) $(DC_AICAFLOW_DRIVER))) build/dc/check)
endif
dc-check: build/dc/imports.ok build/dc/check.txt $(READS) $(if $(BODY_C),build/dc/offsets.ok)
	@$(call status,census,$(call image_dir,1st_read)/census.txt)
	$(Q)$(python_cmd) tools/census.py

# make dc-check reads each body source's table of offsets, one of the
# Makefile's OFFSETS, which needs no SHC either. tools/offsets.py fails on a
# table with a row that isn't one, and a source with no table stops make by
# the Makefile's rule. A table records nothing of its source's text, so the
# check reads no source. Only make check, where the host runs SHC, holds a
# table's rows to the ones the source's stub build gives. A tree with no
# body source has no table to check. build/dc/offsets.txt is the tables'
# inventory: a source renamed with its table keeps the table's date, and the
# inventory has the check run again. So does a change to the check's command
ifneq ($(DC_GOALS),)
$(call record,build/dc/offsets.txt,$(OFFSETS))
endif
define dc_offsets
$(Q)$(python_cmd) tools/offsets.py $(sort $(BODY_C))
$(Q)mkdir -p $(@D) && touch $@
endef
build/dc/offsets.ok: build/dc/offsets.txt $(OFFSETS) tools/offsets.py tools/regions.py tools/csource.py \
		tools/layout.py tools/tables.py tools/tool.py \
		$$(call dc_recorded,build/dc/offsets.txt,dc_offsets)
	@$(call status,offset,$(words $(OFFSETS)) tables)
	$(dc_offsets)

# make dc's link compresses each .PRS image with build/prskit, which the
# host's C compiler builds. DC_COMPRESSED is two files as build/prskit
# compresses them, so the sums show whether two hosts' builds of prskit
# compress alike: prskit's library, a text whose bytes tools/SHA256SUMS pins,
# and the archive, SH-4 code as an image is. Each names its source first, and
# the one recipe compresses that
DC_COMPRESSED := build/dc/check/prskit.c.prs build/dc/check/libsh4zam.a.prs
dc_compress = mkdir -p $(@D) && build/prskit compress $< $@
build/dc/check/prskit.c.prs: tools/prskit/prskit.c build/prskit $$(call dc_recorded,tools/prskit/prskit.c,dc_compress)
build/dc/check/libsh4zam.a.prs: $(DC_SH4ZAM_LIB) build/prskit $$(call dc_recorded,$(DC_SH4ZAM_LIB),dc_compress)
$(DC_COMPRESSED):
	$(Q)$(dc_compress)

# build/dc/check.txt holds sha256sum's line, a hash and a path, for each of
# DC_CHECKED, for the archives, for each of DC_COMPRESSED and for the
# toolchain's libgcc.a, whose members make dc's link takes. The lines lie in
# the order of their paths in the C locale, as SHA256SUMS's do, so two hosts
# that built the same files from one checkout path and SH_ELF write the same
# text, and diff names each file that differs. libgcc.a's path opens with SH_ELF, so under
# another SH_ELF its line names another path, and takes another place in the
# order. The lines reach sort through a file, not a pipe, which would end
# with sort's status: the recipe fails where sha256sum can't read a file.
# build/dc/check/objects.txt is DC_CHECKED's inventory. It has the sums
# written again once an object joins or leaves, and it gives the recipe the
# objects' paths: make hands the shell a command as one argument, and the
# paths would fill half the 128 KB Linux allows one. The linker's stamp holds
# libgcc.a's hash, so the sums are written again with another libgcc.a
ifneq ($(DC_GOALS),)
$(call record,build/dc/check/objects.txt,$(sort $(DC_CHECKED)))
endif
define dc_sums
$(Q)sha256sum $$(cat $<) $(DC_SH4ZAM_LIB) $(DC_DIVIDE_LIB) $(DC_COMPRESSED) $(LIBGCC) > $@.tmp
$(Q)LC_ALL=C sort -k 2 $@.tmp > $@ && rm $@.tmp
endef
build/dc/check.txt: build/dc/check/objects.txt $(DC_CHECKED) $(DC_SH4ZAM_LIB) $(DC_DIVIDE_LIB) $(DC_COMPRESSED) $(LD_ID) \
		$$(call dc_recorded,build/dc/check/objects.txt,dc_sums)
	@$(call status,sums,$@)
	$(dc_sums)

# The toolchain make builds where SH_ELF names tools/sh-elf: binutils, and
# GCC for C alone with the libgcc of its one multilib, whose division, copy
# and double routines GCC's code calls. GMP, MPFR and MPC build inside GCC's
# tree, which builds GMP for no CPU in particular, so GMP needs no m4. The
# recipe fetches the sources itself, as SHC's does. It builds under
# build/toolchain/ and installs in tools/sh-elf.part. It fails there where
# GCC's build installed no file of one of LINK_TIME_TOOLS' names, so no
# toolchain that can't run make dc's link-time compile takes tools/sh-elf's
# place. Then it writes the toolchain's receipt, request.txt, which is
# SH_ELF_REQUEST. tools/sh-elf.part then takes tools/sh-elf's place, whole,
# and the recipe removes the sources and the build
SH_ELF_PREFIX := $(call quoted,$(CURDIR)/tools/sh-elf.part)
# $(call sh_elf,PACKAGE,COMMAND) runs COMMAND in PACKAGE's build directory and
# adds its output to PACKAGE's log, which a failure names. It enters the
# directory with cd -P, which names it in PWD through no symlink, as CURDIR
# names the checkout: GCC takes the directory of a compile from PWD, and
# sh_elf_map's path must open it, where a symlink led to the checkout too. No
# make that COMMAND runs inherits this make's flags, its jobserver among them,
# and no configure a CFLAGS_FOR_TARGET, which would compile libgcc.a under
# flags the receipt doesn't name. Binutils takes REGION for a linker
# script's memory region. A game region there leaves a bare jp, us or eu
# after output sections, which ld rejects even for a link with no inputs.
# SH_ELF_MAKE and SH_ELF_INSTALL run this make's own executable, $(MAKE). The
# first builds a package with this make's -j, if it has one, and the second
# installs it with one job. MAKEINFO=true keeps each from writing a manual,
# which would need makeinfo
sh_elf = (mkdir -p build/toolchain/$1.build && cd -P build/toolchain/$1.build && \
	unset MAKEFLAGS MFLAGS MAKELEVEL REGION CFLAGS_FOR_TARGET && $2) >> build/toolchain/$1.log 2>&1 || \
	(echo 'build/toolchain/$1.log: $1 failed'; false)
SH_ELF_MAKE = $(MAKE) $(filter -j%,$(MAKEFLAGS))
SH_ELF_INSTALL = $(MAKE)
# libgcc_tm.h is made before libgcc: its t-sh doesn't make
# unwind-dw2-Os-4-200.o wait for it
tools/sh-elf/bin/sh-elf-gcc:
	@$(call status,fetch,tools/sh-elf.src)
	$(Q)rm -rf tools/sh-elf.src && mkdir -p tools/sh-elf.src$(foreach s,$(SH_ELF_SOURCES), && $(call fetch,https://ftp.gnu.org/gnu/$s,tools/sh-elf.src/$(notdir $s)))
	@$(call status,build,tools/sh-elf)
	$(Q)rm -rf build/toolchain tools/sh-elf.part
	$(Q)for p in binutils gcc gcc/gmp gcc/mpfr gcc/mpc; do mkdir -p build/toolchain/$$p && \
		tar -xf tools/sh-elf.src/$${p#gcc/}-*.tar.* -C build/toolchain/$$p --strip-components=1 || exit 1; done
	$(Q)$(call sh_elf,binutils,../binutils/configure --prefix=$(SH_ELF_PREFIX) $(SH_ELF_BINUTILS))
	$(Q)$(call sh_elf,binutils,$(SH_ELF_MAKE) MAKEINFO=true && $(SH_ELF_INSTALL) install MAKEINFO=true)
	$(Q)$(call sh_elf,gcc,PATH=$(SH_ELF_PREFIX)/bin:$$PATH && export PATH && \
		../gcc/configure --prefix=$(SH_ELF_PREFIX) $(SH_ELF_GCC) $(call sh_elf_map,$(call quoted,$(CURDIR))) && \
		$(SH_ELF_MAKE) all-gcc configure-target-libgcc MAKEINFO=true && \
		$(SH_ELF_MAKE) -C sh-elf/libgcc libgcc_tm.h && $(SH_ELF_MAKE) all-target-libgcc MAKEINFO=true && \
		$(SH_ELF_INSTALL) install-gcc install-target-libgcc MAKEINFO=true)
	$(Q)for f in $(LINK_TIME_TOOLS); do ls tools/sh-elf.part/libexec/gcc/sh-elf/*/$$f > /dev/null 2>&1 || \
		{ echo "tools/sh-elf.part: GCC's build installed no $$f, which make dc's link-time compile runs"; exit 1; }; done
	$(Q)printf '%s\n' $(call quoted,$(SH_ELF_REQUEST)) > tools/sh-elf.part/request.txt
	$(Q)rm -rf tools/sh-elf && mv tools/sh-elf.part tools/sh-elf
	$(Q)rm -rf tools/sh-elf.src build/toolchain

# Fetch the complete library by commit and verify each file against its hash.
# Pin upstream's headers, sources and license by their individual hashes,
# and with them AGENTS.md, upstream's guide for coding agents, as the
# commit below has them. That commit is past v0.11.0 and includes YZX Euler
# rotations, shz_fipr(), vec2 perps, SH4 debug asserts, and scalar/complex
# FMA optimizations. The guide is a document: the library's objects come from
# source/sh4/ and GCC searches include/, so no compile reads a file at the
# pin's root. make fetches a file that is missing, and each of UNFETCHED
# though it is in place. A file in place that is not UNFETCHED has no
# prerequisite, so make leaves it and its date alone
SH4ZAM_AT := https://raw.githubusercontent.com/gyrovorbis/sh4zam/1707a39701429066c6eb5787d2dbe6670be27cb6
# sh4zam_unlinked fails, naming each, where tools/sh4zam/ or a directory
# under it is a link to a directory: a fetch would write through it to a
# file outside tools/sh4zam/, and FETCHED's recipe would remove the link,
# which no pin lists, and record a fetch whose files no compile can then
# read. So each recipe that writes under tools/sh4zam/ runs it first, and
# writes nothing where it fails. find names a link and goes no further
sh4zam_unlinked = { [ ! -d tools/sh4zam ] || ! find tools/sh4zam -type l -exec test -d {} ';' -print | \
	sed 's|$$|: a link to a directory, which make writes no file through; remove it, and make fetches what it holds|' | \
	grep .; }
# A fetch removes its .part first, so curl writes a new file: through a link
# in the .part's place, curl would write the pinned file outside
# tools/sh4zam/, and mv would put the link in the file's place
$(SH4ZAM):
	@$(call status,fetch,$@)
	$(Q)$(sh4zam_unlinked) && rm -f $(FETCHED) $@.part && mkdir -p $(@D) && \
		$(call fetch,$(SH4ZAM_AT)/$(@:tools/sh4zam/%=%),$@)
$(UNFETCHED): FORCE
# sh4zam_unlisted stops make where tools/sh4zam/ holds a file other than
# FETCHED: with no file of SH4ZAM's listed, FETCHED's recipe would remove it
sh4zam_unlisted = $(if $(shell $(sh4zam_held)),$(error tools/SHA256SUMS: no line for a file under tools/sh4zam/, \
	so make removes none))
# sh4zam_checked checks each file of SH4ZAM's against its line, and fails
# where one differs
sh4zam_checked = { $(sh4zam_sums) | sha256sum -c --quiet - || \
	{ echo 'tools/sh4zam: a file differs from its line of tools/SHA256SUMS; make fetches it again'; false; }; }
# Each fetch removes FETCHED, which make writes only once every file is in
# place. After a run of fetches cut short, make fetches each file the run
# left missing or with another hash than its line's, and no file it put in
# place. Once every file is in place, FETCHED's recipe checks each against
# its line once more, since one can change after make hashes it, and a file
# that fails leaves no FETCHED. Then the recipe removes each other file or
# link under tools/sh4zam/, one an earlier pin listed or one put there
# since, and writes FETCHED.
# find hands each path whole to the shell that removes it, a newline in its
# name and all, and fails on a directory it can't read, which stops the
# recipe before it writes FETCHED. A STALE fetch forces the recipe, since
# another pin can leave every file it lists as it was, and FETCHED newer
# than each of them.
# A manifest that names no file of SH4ZAM's, as one that awk couldn't read
# gives, stops it before it removes any of the files in place. With none in
# place, the recipe records that no file was fetched
$(FETCHED): $(SH4ZAM) $(if $(STALE),FORCE)
	$(if $(SH4ZAM),,$(sh4zam_unlisted))
	$(Q)$(sh4zam_unlinked)
	$(Q)rm -f $@ $(if $(SH4ZAM),&& $(sh4zam_checked))
	$(Q)$(sh4zam_held) -exec sh -c 'for f do for l in $(SH4ZAM); do [ "$$f" != "$$l" ] || continue 2; done; \
		rm -f "$$f" || exit 1; done' sh {} +
	$(Q)mkdir -p $(@D) && $(sh4zam_sums) > $@
