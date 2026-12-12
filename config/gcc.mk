# make dc's compiler: GCC's and GNU as's flags, the pragmas GCC may ignore
# and the contracts of abi functions. make reads it through dc.mk, make
# dc's rules, for DC_GOALS alone, and no SHC object depends on it. SHC's
# flags for a source, which GCC reads too, are compilers.mk's, and
# what the port links in place of what, config/dreamcast.mk's

# GAS_CHECKS, which GNU as takes wherever it assembles: the .src files,
# SH4ZAM's assembly, and through GCC's -Wa, GCC's code and the inline
# assembly's text. GNU as takes SH-4's instructions alone, as asmsh does,
# where GCC's driver would ask it for SH-4A's, and fails on a warning, as
# asmsh's assemblies do
GAS_CHECKS := --isa=sh4 --fatal-warnings
# GNU as assembles the .src files little-endian, with no padding after a
# section's last byte, which asmsh doesn't write
GASFLAGS := $(GAS_CHECKS) --little --no-pad-sections
# SH4ZAM_INCLUDE, SH4ZAM's include directory, whose headers GCC reads as
# system headers. tools/floats.py leaves their constants and arithmetic as
# GCC reads them
SH4ZAM_INCLUDE := tools/sh4zam/include

# GCC_TARGET, the target and the toolchain, which every compile takes. GCC
# writes code for little-endian SH-4 under one FPU model: floats pass in FR4
# on, where SHC's code and assembly take them, and double is float, as
# -fpu=single and -double=float make it for SHC. Under SHC, an SDK source
# with neither flag, and each of the five runtime members compilers.mk
# builds without -fpu=single, keeps a 64-bit double. The five spell theirs
# long double, 64 bits for both compilers. SH4ZAM's headers take its SH-4
# back end, SHZ_SH4, whose sources dc.mk archives, only under a
# single-precision FPU model, as this one is. No -D pins SHZ_BACKEND: a pin
# would take that back end under any model
GCC_TARGET := -ml -m4-single-only
# GCC emits FSCA and FSRRA under -ffast-math (which every game and SH4ZAM
# compile takes, except GCC_UNFUSED's unfused.o), turning x / sqrtf(y) into
# x * FSRRA(y) and letting SH4ZAM's radian sincos take GCC's builtins.
# GCC_ABI takes both, though neither changes a call or a layout
GCC_TARGET += -mfsca -mfsrra
# GCC reads the C as C17 with GNU's extensions: sg_xpt.h's enum bool doesn't
# parse as C23
GCC_TARGET += -std=gnu17
# GCC's own headers need no C library's, and GCC takes no library function's
# name for a builtin of its own, so a call by such a name alone stays a call.
# A header may still name a builtin, as sdk/include/mathf.h's sqrtf does,
# and the link-time compile may fold a body it sees. GCC's code may still
# call memcpy, memmove, memset or memcmp where the C doesn't: GCC requires
# those of a freestanding environment. SH4ZAM's headers include no
# threads.h, which neither the SDK nor GCC's own headers hold, and its one
# thread-local, the software back end's XMTRX, isn't built
GCC_TARGET += -ffreestanding
# GCC reads no host header: the route's include directories come first, as
# SHC searches them, then SH4ZAM's, which the non-matching code includes,
# and GCC's own, where -iwithprefix would put it. GCC's own is named by
# SH_ELF's path, as given, since -iwithprefix names it by its absolute path.
# The preprocessed source's line markers hold that path, and GCC's code can
# differ with them: one register of the Egg Hornet's flight step differed
# between two checkouts. GCC's version is part of the path, so the shell
# expands a glob, as for dc.mk's LIBGCC
GCC_TARGET += -nostdinc -isystem $(SH4ZAM_INCLUDE) -idirafter $(SH_ELF)/lib/gcc/sh-elf/*/include
GCC_TARGET += $(GAS_CHECKS:%=-Wa,%)
# Each object keeps GCC's debugging information, DWARF, which writes no byte
# of the code or data. make dc reads each declaration's type from it, and
# the final ELFs keep it for a debugger, of each object that keeps its own
# code: GCC_LTO_LINK's code, in the others' place, holds none
GCC_TARGET += -g
# DWARF names the checkout's directory, CURDIR, as ., so no object, nor an
# ELF that links it, holds the checkout's path, but where a symlink led to
# the checkout: GCC takes the compile's directory from PWD, which a shell
# keeps as the path that led to it. A GCC outside the checkout still names
# its own include directory. The preprocessed source names no working
# directory either, and names each file by its path from the checkout, but
# GCC's own headers, by SH_ELF's
GCC_TARGET += $(call quoted,-fdebug-prefix-map=$(CURDIR)=.) -fno-working-directory
# make dc builds the non-matching code for the Dreamcast: it defines both
# switches a guard tests (PORTS.md#switches), and the build's region and
# each region's macro, as SHC's builds do (TOOLCHAIN.md#regions)
GCC_TARGET += -DNONMATCHING -DDREAMCAST $(REGION_CPP)
# SH4ZAM's arctangent of seven terms, which the runtime's atan2f runs, lies
# within 1.0e-6 radians of atan2's, a hundredth of a Ninja angle unit
GCC_TARGET += -DSHZ_ATAN2F_TERMS=7
# SH4ZAM's dots and squared lengths run FIPR, by a toggle its header calls
# private. By default they multiply and add in C: built so, GCC's warning of
# an uninitialized read fails src/collision/ground.c's compile, and past it
# make dc-order moves two warm rows and 1ST_READ's .text takes 12,544 bytes
# more, ending 2,192 bytes short of .rodata's page, and the .text of 27
# overlays changes, 1,344 bytes more in all (PORTS.md#sh4zam-and-the-runtime)
GCC_TARGET += -DSHZ_SH4_DOT_FIPR
# The shipping build defines NDEBUG, so assert checks nothing, as SH4ZAM's
# documentation asks of a release build: its copies assert their arguments'
# alignment and size. sdk/include/assert.h alone reads NDEBUG, for SH4ZAM's
# assertions and the tree's own. No goal builds without it: a build with
# this line taken out checks them all, and a false assertion then traps, as
# assert.h says
GCC_TARGET += -DNDEBUG
# GCC_ZEROS_IN_DATA, which each C object make dc compiles takes, keeps an
# object initialized to zero in .data, as SHC keeps it in D, so the file a
# loader reads of an image that links it holds its zeros: 25 images' files
# end before a bss that neither their startup nor their loader zeroes
GCC_ZEROS_IN_DATA := -fno-zero-initialized-in-bss
# GCC_AS_SHC, the tree's C as SHC compiles it. An access may reach an object
# through another type, as a view's do, and GCC, like SHC, doesn't assume
# that accesses of two types reach two objects
GCC_AS_SHC := -fno-strict-aliasing
# A null test after a dereference stays, as SHC keeps it
GCC_AS_SHC += -fno-delete-null-pointer-checks
# Signed addition, subtraction and multiplication wrap, as SHC's do
GCC_AS_SHC += -fwrapv
# Dreamcast game C compiles with stock GCC -ffast-math -ffp-contract=fast
# -mno-ieee, matching libsh4zam.a. Negated float compares such as !(a > b)
# compile to a single FCMP/GT with no __unordsf2 call, and FMAC fuses
# products into sums except in GCC_UNFUSED objects and shz_opaquef sites.
# NaN, infinity, and -0.0F checks inspect IEEE-754 bit patterns through
# sdk/include/float_bits.h. An image's content still runs tools/floats.py so
# its bytes match the retail disc (dc.mk's gcc)
GCC_AS_SHC += -ffast-math -ffp-contract=fast -mno-ieee
# GCC_LAYOUT, how the tree's objects lay out what they hold, as its C and its
# tools read it. Each function starts a section of its own, at offset 0, so a
# branch to it from the inline assembly's P lands on it: GNU as relocates a
# branch to a symbol of another section past the symbol by its offset there.
# tools/inline.py lets a body branch to its file's C functions on that alone
GCC_LAYOUT := -ffunction-sections
# A structure's member aligns to at most 4, as under SHC. No type the
# structures hold aligns past 4 but NJS_MATRIX, which sdk/include/njtypes.h
# aligns to 8 under GCC for its own objects and in a view and a light, which
# each start with one, so each layout stays SHC's but that of a structure of
# the game's that #pragma pack(8) wraps to put its matrix on an 8-byte
# boundary, as src/player/lockon.h's, which no datum of the disc's takes
GCC_LAYOUT += -fpack-struct=4
# GCC_ABI, the options of GCC_TARGET's and GCC_LAYOUT's that give how a call
# passes each value and how a type lays out, which tools/decls.py's model of
# GCC's SH ABI takes and holds each C unit to
GCC_ABI = $(filter -m% -fpack-struct=%,$(GCC_TARGET) $(GCC_LAYOUT))
# GCC_WARNINGS, which every compile takes. Each warning fails the compile.
# GCC warns, but not of these classes, which flag well-defined C, whose
# meaning is the same under either compiler: an unused name, braces left
# out, an address tested as true, a product's or a shift's truth, an
# enumerator no case names. Nor of a pragma GCC doesn't know: GCC may ignore
# SHC's #pragma inline, which steers SHC's inlining alone, and #pragma
# section: the link binds by name, and the memory contract places each
# record a loader reads at a fixed offset, as gdfs.c's handle below.
# test_make_dc.Pragmas holds that no other reaches GCC: #pragma
# global_register, whose variable the inline bodies take in a register, sits
# on the matching side of its guard
GCC_WARNINGS := -Wall -Wno-unused -Wno-missing-braces -Wno-address -Wno-int-in-bool-context -Wno-switch \
	-Wno-unknown-pragmas -Werror
# GCC_HOT, the sources GCC compiles at -O2: the code a busy frame spends its
# time in, profiled in a model of the console at 16:9 and 60 fps. Each
# comment gives a pattern's largest share of a scene's busy frame, its time
# less the vsync waits, or what -Os added to Emerald Coast's busy frame. A
# console's own figures still want comparison. The renderer, each model's
# points, strips and clips: 67%, Station Square
GCC_HOT := src/draw/model.c engine/dc/sprite.c
# The sprite drawer: 4.0%, Chaos 0
GCC_HOT += engine/dc/njSprite.c
# Kamui's vertex render state, set for each mesh: 8.4%, Chaos 0
GCC_HOT += sdk/ninja/kmvertex_kamui_lib.c
# Ninja's mesh headers: 2.9%, Chaos 0
GCC_HOT += sdk/ninja/njkm.c
# Ninja's matrix stack and transforms, per node: njPushMatrix's 3.0%, Chaos 0.
# And the SH4ZAM bodies make dc compiles in place of Ninja's matrix and
# vector assembly
GCC_HOT += sdk/ninja/nj%Matrix.c sdk/ninja/njTranslate% sdk/ninja/njRotate% sdk/ninja/njScale% sdk/ninja/njCalc%
GCC_HOT += engine/dc/ninja/% engine/dc/turn.c engine/dc/xmtrx.c
# Ninja's primitive draws and their near clip: 1.6%, Speed Highway
GCC_HOT += sdk/ninja/njDraw% sdk/ninja/njNearClipping%
# The game's motion and pose walks, per node: 3.1%, Chaos 0
GCC_HOT += src/draw/action.c src/draw/pose.c
# Collision's sweeps and searches: 6.9%, Station Square; and the SH4ZAM
# replacements for collision meshes and vector/angle/color math
GCC_HOT += src/collision/polygon.c src/collision/world.c src/collision/collision.c
GCC_HOT += engine/dc/mesh.c engine/dc/math.c
# The placement walk: 3.0%, Speed Highway
GCC_HOT += src/object/placement.c
# Path sampling: 2.1%, Station Square
GCC_HOT += src/path/path.c
# ADX's audio decode: 2.3%, Station Square
GCC_HOT += sdk/sofdec/adx_dcda.c
# The arctangent, SH4ZAM's in atan2f.c: the runtime's took 1.9%, Speed
# Highway
GCC_HOT += sdk/runtime/atan2f.c
# The arcsine and the arccosine, SH4ZAM's in asinf.c and acosf.c, and
# memcpy, whose helpers -O2 inlines: with the runtime's arctangent helpers,
# 0.8% added at -Os, Emerald Coast
GCC_HOT += sdk/runtime/asinf.c sdk/runtime/acosf.c sdk/runtime/memcpy.c
# The player's step and welds, the camera, the rings' attraction, and
# util.c's sphere tests: 0.3% added at -Os, Emerald Coast
GCC_HOT += src/player/player.c src/camera/camera.c src/object/ring.c src/system/util.c
# Path-curve hot paths (expanded after the four-file measurement above)
GCC_HOT += src/path/curve.c src/path/steps.c
# The sine's series, the VMU screen's pack and unpack, and Emerald Coast's
# footprints, which -O2 inlines or unrolls: with the runtime's arctangent
# series, 0.4% added at -Os, Emerald Coast
GCC_HOT += sdk/runtime/_a_sins.c src/vmu/draw.c modules/stg01/footprints.c
# GCC_OPTIMIZE, a source's level: -O2 for GCC_HOT's, -Os for the rest, whose
# smaller code is the images' room in retail's memory map. Where SHC takes
# -optimize=0, GCC takes -O0 after either unless GCC_IGNORE_SHC_O0 names the
# source
GCC_OPTIMIZE = $(if $(filter $(GCC_HOT),$<),-O2,-Os)
# Sources whose SHC flags carry -optimize=0 for matching builds alone (no
# setjmp or non-volatile MMIO spinloop): compile at GCC_OPTIMIZE rather than
# inheriting SHC's -O0. pdmain.c's pdExecPeripheralServer runs every frame
# (pure Maple packet unpacking; US/EU already optimize it)
GCC_IGNORE_SHC_O0 := sdk/shinobi/pdmain.c
# GCCFLAGS, GCC's flags for the tree's C. dc.mk's gcc_flags follows them
# with -O0 where a source's SHC flags call for it. A source of
# config/dreamcast.mk's, which no SHC builds, takes them too: it reads and
# writes the game's structures, in their layout. Two kinds of object take
# them: game C, whose objects join each image's link-time compile but those
# GCC_LTO names below, and each image's content, data whose floats the
# float pass gives SHC's values. SH4ZAM's archive is a third kind, under
# flags of its own
GCCFLAGS = $(GCC_TARGET) $(GCC_OPTIMIZE) $(GCC_ZEROS_IN_DATA) $(GCC_AS_SHC) $(GCC_LAYOUT) $(GCC_WARNINGS)
# GCC_SH4ZAM_FLAGS, SH4ZAM's archive's flags: compiled at -O2 with the same
# -ffast-math -ffp-contract=fast -mno-ieee float flags as game C, while
# keeping SH4ZAM's native struct layout without -fpack-struct=4.
GCC_SH4ZAM_FLAGS := $(GCC_TARGET) -O2 $(GCC_ZEROS_IN_DATA) -ffast-math -ffp-contract=fast -mno-ieee $(GCC_WARNINGS)
build/dc/sh4zam/%.o: private GCCFLAGS := $(GCC_SH4ZAM_FLAGS)
# GCC_UNFUSED keeps exact separate FMUL + FSUB rounding outside LTO for
# polygon_normal (engine/dc/unfused.c), so flat axis-aligned collision faces
# keep an exact 0.0F normal component with 0 FMACs
GCC_UNFUSED := -fno-fast-math -ffp-contract=off
build/dc/engine/dc/unfused.o: private GCCFLAGS += $(GCC_UNFUSED)
# GCC_LTO, which make dc's C objects take, but a source's split from its
# inline assembly, whose P branches to its C by ld's file order, an image's
# content, whose data keeps its source's order, and the object of a source
# that a row of a kernel table names, whose own code or data the row places
# (dc.mk's DC_LTO_OBJ): each object holds GCC's
# intermediate code beside its own code. tools/ld.py compiles each image's
# intermediate code whole before its passes, and links the code GCC keeps
# of each object in the object's place. The object's own code
# stays for what reads it before the link: the census, the import plan and
# make dc-check's sums. GCC names the intermediate code's sections by a
# random seed, which the object's path gives, so two builds write one object
GCC_LTO = -flto -ffat-lto-objects -frandom-seed=$@
# GCC_APART, the C sources, as a compile reads them, whose objects stay out
# of that compile all the same: each defines a datum that another source
# declares with another type. The C runtime's routines read its float
# constants as words, and Shinobi's start reads its version so. Two objects
# hold that, and one compile of both may not, so the compile fails on such a
# pair (-Werror=lto-type-mismatch): the definer's object keeps its own code,
# and no two such declarations meet
GCC_APART := sdk/runtime/consts.c sdk/shinobi/_0sbver.c engine/dc/unfused.c
# GCC_LTO_LINK, that compile's flags. The intermediate code carries options
# of each object's compile, a function's level and delayed branches among
# them, which GCC merges by its own rules where objects differ, and which a
# flag on this line may override. Inlining across objects puts one object's
# code in another's function. So the image's code is promised no object's
# own flags, its float contraction among them: an expression that must keep
# its own flags lies in an object this compile doesn't take. GCC takes
# these from the command line alone: one object for each object's code,
# each function and each datum in a section of its own, so that a row of
# the spec places what it placed of the object, and the zeros in data, as
# GCC_ZEROS_IN_DATA keeps them. The level gives the whole program's passes,
# as inlining across objects, and eight compiles run at once. The code
# holds no DWARF: tools/decls.py reads each object's.
#
# GCC also runs passes over the whole program, and one of them folds
# arithmetic: where a function passes on an argument times a constant and
# every caller gives it a constant, GCC computes the product as it
# compiles. The line takes GCC_AS_SHC, so that those passes run under the
# flags each game object's compile takes. The line's -m options are
# GCC_TARGET's, so the code is for the target each object's is, and
# GCC_AS_SHC's -mno-ieee. GNU as assembles the code under GAS_CHECKS, as
# it assembles each object's.
# -fuse-linker-plugin fails the compile in a toolchain that holds no plugin
# for the linker, through which the linker tells GCC which names the other
# inputs take. -Werror fails it on a warning of GCC's, as GCC_WARNINGS fails
# each object's compile, and tools/ld.py fails it on a warning any program
# it runs prints
GCC_LTO_LINK := $(filter -m%,$(GCC_TARGET)) -O2 -flto=8 -flto-partition=1to1 -fuse-linker-plugin \
	-ffunction-sections -fdata-sections $(GCC_ZEROS_IN_DATA) $(GCC_AS_SHC) $(GAS_CHECKS:%=-Wa,%) -Werror -g0
# Out-of-line implementations whose public names are inlined via macros in
# sdk/include/ninja_zam.h
build/dc/sdk/ninja/njAddVector.o build/dc/sdk/ninja/njCalcVector.o \
build/dc/sdk/ninja/njRotateX.o build/dc/sdk/ninja/njRotateY.o \
build/dc/sdk/ninja/njRotateZ.o build/dc/sdk/ninja/njSubVector.o \
build/dc/sdk/ninja/njUnitMatrix.o: private GCCFLAGS += -DNINJA_ZAM_OUT_OF_LINE
# GCC 16.2 fills a BF/S's slot in car_drive with the taken arm's
# instruction, while the fall-through reads the register it writes
build/dc/modules/adv00/traffic.o: private GCCFLAGS += -fno-delayed-branch
# CONTRACTS names each of an object's @asm abi functions, and each inline
# body that tools/tags.py --abi finds may not be call-safe, with how its GCC
# callers meet its contract beside it, as PORTS.md#inline-assembly says.
# No GCC code calls these: the hardware enters the two vector stubs, or
# engine/dc/crash.c's entries jump to copies of them with each register as
# the event left it. The stubs jump to the two masters, and the masters call
# the vector table's handlers, syIntBrkRteRte among them. C copies the two
# stubs to VBR, and stores only the masters' and syIntBrkRteRte's addresses.
# syIntMasterISR's tag is open, so it takes no contract
build/dc/sdk/shinobi/syIntIsr.o: CONTRACTS := syIntExpISRTop syIntISRTop syIntMasterISR_2 syIntBrkRteRte
# An interrupt that asked for a switch returns to syFbrSwitchToFiber_ISR_START,
# and the file's switches jump to save_context and patch_interrupt_return
build/dc/sdk/shinobi/sg_syf2.o: CONTRACTS := syFbrSwitchToFiber_ISR_START save_context patch_interrupt_return
# No source calls _SetSP
build/dc/src/system/crt0.o build/dc/loader/stack.o: CONTRACTS := _SetSP
# thread_yield returns to its caller on the thread's next turn with R8 to
# R15, FR12 to FR15, GBR, MACH and MACL as the caller left them, every
# register GCC keeps across a call among them. resume and run return to no
# caller: each goes on in the running thread, run with the entry and the
# argument GCC passes in R4 and R5. prepare stores the GBR, MACH, MACL and
# FR12 to FR15 that thread_start's caller left, which seed only the new
# thread's first turn, and GCC's code sets each before it reads it
build/dc/src/system/thread.o: CONTRACTS := thread_yield resume run prepare
# longjmp returns to no caller: it goes on past the setjmp that filled its
# env, with that setjmp's R15, or in a new fiber's function on the fiber's
# own stack, as rfCreateFiber writes them. GCC takes setjmp as returning
# twice, so rfiber.c's code keeps what lives across it in its frame, which
# stays live while the scheduler or the sleeping fiber is away
build/dc/sdk/runtime/longjmp.o: CONTRACTS := longjmp
# queue_cursor and sq_cursor take R8 as global register variables, under GCC
# as under SHC, so GCC's code in these objects keeps nothing else in R8.
# save_queue_cursor stores the R8 an entry point's caller left, and
# restore_queue_cursor gives it back
build/dc/sdk/ninja/njModel.o: CONTRACTS := restore_queue_cursor
build/dc/sdk/ninja/njModelS.o: CONTRACTS := save_queue_cursor restore_queue_cursor
# Only lt_rgb_lights_body's calls through _nj_rgb_lt_func_, which
# njSetLightQueue fills, enter these, as under SHC. It clears FR3 and FR11
# for each call, which the FIPRs take as fourth terms times the 0 in FR7, and
# keeps R5 to R7 across it, which each leaves. lt_rgb_08, lt_rgb_10,
# lt_rgb_20, lt_rgb_13 and lt_rgb_25 keep R5, and the last four FR1, across
# their calls of _lt_power, lt_power_body's label, and the body writes only
# R0, R1, R4, FR0 and FR4
build/dc/sdk/ninja/njLtSrcs.o: CONTRACTS := lt_rgb_02 lt_rgb_82 lt_rgb_04 lt_rgb_c4 lt_rgb_08 lt_rgb_88 \
    lt_rgb_c8 lt_rgb_10 lt_rgb_90 lt_rgb_20 lt_rgb_a0 lt_rgb_e0 lt_rgb_03 lt_rgb_83 lt_rgb_05 lt_rgb_c5 \
    lt_rgb_13 lt_rgb_93 lt_rgb_25 lt_rgb_a5 lt_rgb_e5
# njCreateLight ends at its call of create_light, as the if (0) after it
# never runs, so the body's early RTS and its closing JMP to njUnitMatrix end
# njCreateLight, as in SHC's expansion. The body keeps &l->attr in R7 and
# &l->ltcal in R6 across its calls of light_power and light_scale_color:
# light_power_body writes neither, and under GCC _light_scale_color is a
# veneer that keeps both around its call of the C
build/dc/sdk/ninja/njCreateLight.o: CONTRACTS := create_light
# An image's content is its gen/ ranges' data, which make dc links at the
# disc's addresses to check it: each definition takes a section of its own,
# which the check's link places at its address. Its zeros stay data, as the
# disc stores them, as GCCFLAGS keeps every object's. GCC writes the
# definitions in their source's order, the image's, and the final link keeps
# that order within .rodata and within .data. A range is all .rodata or all
# .data, so a read that runs past a definition meets the next of its range, as
# on the disc
build/dc/gen/%/content.o: private GCCFLAGS += -fdata-sections -fno-toplevel-reorder
# Each variable gdfs.c defines takes a section of its own, so that the memory
# contract can place gdg_fs_libhdl, its library handle, in the head, where the
# startup reads handles. SHC's #pragma section LH puts the handle in DSGLH
build/dc/sdk/shinobi/gdfs.o: private GCCFLAGS += -fdata-sections
build/dc/loader/sdk/gdfs.o: private GCCFLAGS += -fdata-sections
# Each variable summary.c defines takes a section of its own, so that the
# memory contract can place summary_entries, its entry table, at the module's
# start, where the main loop reads it. SHC's #pragma section HEAD puts the
# table in DHEAD
build/dc/modules/summary/summary.o: private GCCFLAGS += -fdata-sections
build/dc/modules/alertwnd/card_notice.o: private GCCFLAGS += -fdata-sections
# Each variable njkm.c and njGlobal.c defines takes a section of its own, so
# kernel.txt's data rows place only _nj_parameterkm_ and
# _nj_current_matrix_ptr_ in the padded .bss opener rather than pulling all of
# njGlobal.c's cold .bss along with them
build/dc/sdk/ninja/njkm.o: private GCCFLAGS += -fdata-sections
build/dc/sdk/ninja/njGlobal.o: private GCCFLAGS += -fdata-sections
# Each variable task.c defines takes a section of its own, so only heap_arena's
# section aligns to the 16 KB heap_arena asks, not task.c's other .bss
build/dc/src/system/task.o: private GCCFLAGS += -fdata-sections
# Each variable model.c defines takes a section of its own, so that only
# draw_colors' section aligns to the 16 KB draw_colors asks, not all of
# model.c's .bss. model.c, SA1's layer, includes the Dreamcast engine's
# model walk, which finds the core's, SA1's and the backend's headers by
# name (ENGINE.md#drawing)
build/dc/src/draw/model.o: private GCCFLAGS += -fdata-sections -Iengine/include -Iengine/sa1 -Iengine/dc
# -O3 for the model walk, after GCC_HOT's -O2, as SH4ZAM's author advised
# for the drawer, but for unswitching and path splitting: their copies of
# loops and paths would take its kernels past the instruction cache
build/dc/src/draw/model.o: private GCCFLAGS += -O3 -fno-unswitch-loops -fno-split-paths
# SA1's two sprite layers, Ninja's entries and the game's, take the Dreamcast
# engine's sprite call, which finds those headers by name too
build/dc/src/draw/sprite.o build/dc/sdk/ninja/njSprite.o: private GCCFLAGS += -Iengine/include -Iengine/sa1 -Iengine/dc
# Ninja's screen polygons, 2D polygons and lines, 3D lines and print, and
# its easy models, SA1's layers for them, take their calls the same way
build/dc/sdk/ninja/njDraw.o build/dc/sdk/ninja/njDrawPolygon2D.o build/dc/sdk/ninja/njDrawLine2D.o \
build/dc/sdk/ninja/njDrawLine3D.o build/dc/sdk/ninja/njDebug.o build/dc/sdk/ninja/njModelE.o: private GCCFLAGS += \
	-Iengine/include -Iengine/sa1 -Iengine/dc
# The two cold objects that collect the optional picture trace. Each
# command file records the switch so a normal build drops the recorder.
ifneq ($(filter dc-pictures,$(MAKECMDGOALS)),)
build/dc/engine/dc/owner.o build/dc/engine/dc/overlay.o: private GCCFLAGS += -DOWNER_PICTURES
endif
# the readout submits screen vertices through the same font and strip headers
build/dc/engine/dc/overlay.o: private GCCFLAGS += -Iengine/include -Iengine/sa1 -Iengine/dc
# the game's frame end asks the Dreamcast engine's mode, which 16:9's file
# answers, by the core's call and the backend's header
build/dc/src/system/pace.o build/dc/engine/dc/wide.o: private GCCFLAGS += -Iengine/include -Iengine/dc
# the split frame keeps its draws as the core's kept draw
build/dc/src/system/present.o: private GCCFLAGS += -Iengine/include
