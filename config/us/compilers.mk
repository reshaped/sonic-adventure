# Compiler selection, patches and flags for US 1.005 and Europe 1.003

# SHC 5.1 R03 builds almost all US/EU code: game sources, events and gen/
# ranges under GAME, and Sega's libraries (Ninja, Kamui, Shinobi, sound
# driver, ADX, MW, movie SDK and C runtime) under their library flags.
#
# A few sources keep earlier SHC 5.0 releases:
# - R26 builds sdk/shinobi/ov_main.c (unchanged from Japan 1.007).
# - R32 builds sdk/ninja/kmglobal_kamui_lib.c and src/collision/polygon.c.
# - R10 builds sdk/ninja/njCreateLight.c and the patched / inline-assembly
#   sources under src/ except src/system/matrix_push.c (which builds with
#   5.1 R03).
# TOOLCHAIN.md#releases and TOOLCHAIN.md#flags document the routes and flags.
GAME_RELEASE := V51R03
SDK_RELEASE := V51R03
RUNTIME_RELEASE := V51R03

# build/shckit patches the assembly SHC writes for these sources before asmsh
# assembles them. Ninja's motion members build as plain C under 5.1 R03.
PATCHED_C := $(wildcard sdk/ninja/njControl.c sdk/ninja/njModel.c sdk/ninja/njModelE.c \
             sdk/ninja/njModelS.c src/draw/action.c src/draw/action_link.c)
build/sdk/ninja/njControl.obj: private PATCHES := align-pool
build/sdk/ninja/njModel.obj build/stub/sdk/ninja/njModel.obj: private PATCHES := drop-inline-align align-pool
build/sdk/ninja/njModelE.obj: private PATCHES := drop-inline-align align-pool
build/sdk/ninja/njModelS.obj: private PATCHES := drop-inline-align align-pool
build/src/draw/action.obj: private PATCHES := use-assembler-pools
build/src/draw/action_link.obj: private PATCHES := use-assembler-pools

# ALIGN raises a patched source's section alignment via tools/align.py, and
# POOLS (--pools) aligns each literal pool on the same boundary. In US/EU,
# action.c and action_link.c match with R10, use-assembler-pools, and 32-byte
# code and pool alignment (reproducing the bytes, not the original build method).
build/src/draw/action.obj build/src/draw/action_link.obj: private ALIGN := P 32
build/src/draw/action.obj build/src/draw/action_link.obj: private POOLS := yes

# njCameraMotion.c builds as plain C under 5.1 R03; no source is grafted.
GRAFTED_C :=
DONOR_C := sdk/ninja/njCameraMotionOld.c
# MOVIE.BIN's own SDK members under modules/ build on the SDK route.
MOVIE_SDK := $(shell find modules/movie/sdk -name '*.c')
# SHC takes #pragma inline_asm and #pragma asm only with -code=asmcode, so a
# source with either compiles to assembly, which R32's asmsh assembles. A
# patched or grafted source takes its own route. $(call inline_asm,PATHS)
# names each C source in PATHS, or under a directory there, that holds
# either, as tools/tags.py reads them: a directive, never a comment or a
# literal that mentions one. It stops make when tags.py fails, since a
# partial list would move a source off its route. The Makefile's python_cmd
# names the interpreter, and a makefile that reads this file without the
# Makefile, as tests/test_align.py's does, gets python3
python_cmd ?= python3
inline_asm = $(shell $(TOOL_ENV) $(python_cmd) tools/tags.py --inline $1)$(if $(filter-out 0,$(.SHELLSTATUS)),$(error tools/tags.py --inline failed; make can't tell which sources hold inline assembly))
INLINE_C := $(call inline_asm,sdk src $(MOVIE_SDK))
# GAME_ASMCODE_C builds game C with inline assembly on the game route through
# assembly (GAME flags and headers). polygon.c uses R32 and R32_GAME.
GAME_ASMCODE_C := $(wildcard src/collision/polygon.c)
R32_ASMCODE_C := $(wildcard src/collision/polygon.c)
ASMCODE := $(filter-out $(PATCHED_C) $(GRAFTED_C) $(DONOR_C) $(GAME_ASMCODE_C),$(INLINE_C))
# SDK members with inline assembly that see SDK_INC (including generated body
# headers such as syCache.c's and syIntCtrl.c's text.inc).
SDK_ASMCODE_C := sdk/ninja/njMem.c sdk/ninja/njRotateEx.c sdk/ninja/njScaleEx.c sdk/ninja/njTranslateEx.c \
                 sdk/ninja/njRotateViewYAbsolute.c sdk/shinobi/syCache.c \
                 sdk/shinobi/syIntCtrl.c
# R26 builds Shinobi's overlay library (unchanged from Japan 1.007).
R26_C := $(wildcard sdk/shinobi/ov_main.c)
# The C runtime builds with RUNTIME's flags
RUNTIME_C := $(shell find sdk/runtime -name '*.c')
# Shinobi's GD file system and decoder and ADX's decoder see the SDK's
# headers alone, as the runtime does, and build with their library's flags
GD_C := $(wildcard sdk/shinobi/gdDec.c sdk/sofdec/adx_dcda.c \
         sdk/shinobi/gdctl.c sdk/shinobi/gdfs.c sdk/shinobi/gdfsdir.c \
         sdk/shinobi/gdfshn.c sdk/shinobi/gdfsif.c)
# Kamui's members build with KAMUI's flags and see the game's headers
KAMUI_C := $(wildcard sdk/ninja/*_kamui_lib.c)
# kmglobal_kamui_lib.c keeps R32 and R32_GAME (its object is identical to Japan 1.007).
R32_KAMUI_C := $(wildcard sdk/ninja/kmglobal_kamui_lib.c)
# R10 builds njCreateLight.c and the patched/inline-assembly sources in src/
# except matrix_push.c (which builds with 5.1 R03).
R10_C := $(wildcard sdk/ninja/njCreateLight.c) \
	$(filter-out src/system/matrix_push.c,$(filter src/%,$(PATCHED_C) $(ASMCODE)))
# R32 builds R32_KAMUI_C and R32_ASMCODE_C on the game route.
R32_C := $(R32_KAMUI_C) $(R32_ASMCODE_C)
# The game's C that no SHC compiles, each whole under #ifdef NONMATCHING:
# no SHC route or splits.txt takes it. config/dreamcast.mk links each into
# 1ST_READ.BIN, model.c in model.src's place
# (PORTS.md#where-the-code-lives), and the native slice compiles each too
NONMATCHING_C := src/system/pace.c src/system/port.c src/system/present.c \
    src/event/skip.c src/draw/model.c

# Compiler flags change object bytes; TOOLCHAIN.md#flags says how. SHC's
# builds define DREAMCAST, one of the two switches a guard tests, and not
# NONMATCHING (PORTS.md#switches), and REGION_DEFINES, the build's region
# and each region's macro (TOOLCHAIN.md#regions)
SHCFLAGS := -cpu=sh4 -endian=little -define=DREAMCAST,$(REGION_DEFINES)
# GAME is US 1.005's: Japan's, with -extra=a=1800 in place of -extra=a=800.
# Event sources take it whole, shared event code among them, where Japan's
# took it without its -extra
GAME     := $(SHCFLAGS) -fpu=single -speed -extra=a=1800 -macsave=0
# R32_GAME is Japan's GAME, used by R32_KAMUI_C, R32_ASMCODE_C and tactrl_kamui_lib.c.
R32_GAME := $(SHCFLAGS) -fpu=single -speed -extra=a=800 -macsave=0
# SDK is each SDK member's, to which its library's flags and its own add
SDK      := $(SHCFLAGS)
RUNTIME  := $(SHCFLAGS) -fpu=single
# KAMUI is Kamui's in US 1.005: R32_GAME with -noloop
KAMUI    := $(SHCFLAGS) -fpu=single -speed -noloop -extra=a=800 -macsave=0

# asmsh assembles FSCA and FSRRA only under -private. It takes
# REGION_DEFINES as preprocessor variables, which an .AIF tests
ASMFLAGS := -cpu=sh4 -endian=little -sjis -private -assigna=$(REGION_DEFINES)

# $(call own,SOURCES,FLAGS) adds FLAGS to GAME for each source, a path less
# its .c. A per-source flag names the source's stub object too, where it has
# one, and is private: the object depends on its stub, which would otherwise
# inherit the flag from it and take it twice. own names each source's GCC
# object too, whose compile reads -optimize=0 alone of SHC's flags, as -O0.
# The native slice's object of a source, obj/SOURCE.o under the slice's
# directory, reads three more: it passes through tools/floats.py, which
# reads -fpu=single, -double=float and -aggressive=2. It respells the
# source's floating constants as SHC reads them under the first two. Under
# -aggressive=2 it fails on a division SHC computes by a reciprocal no normal
# float holds exactly. So each line below that adds one of the four to a
# source, or takes -fpu=single from it, names the source's GCC object too,
# by which engine/mk/native.mk finds -double=float's. own names the slice's
# object by a pattern, since make reads this file before the slice names its
# directory
own = $(foreach s,$1,$(eval build/$s.obj build/stub/$s.obj build/dc/$s.o: private GAME += $2)$(eval %/obj/$s.o: private GAME += $2))
$(call own,modules/advertise/game_bug modules/al_race/menu \
    modules/al_race/racer \
    modules/b_chaos0/chaos0 modules/b_chaos0/clock modules/b_chaos2/chaos2 \
    modules/b_chaos4/camera modules/b_chaos4/chaos4 \
    modules/sboard/pillar modules/sboard/sand_frog \
    modules/sboard/sand_gate modules/sboard/sand_smoke \
    modules/stg02/windy modules/stg03/cart_stopper modules/stg04/highway \
    modules/stg07/aoki_switch modules/stg08/big_icicle modules/stg08/futa \
    modules/stg12/shelter \
    src/camera/editor src/draw/state src/enemy/snake src/main \
    src/object/simple src/object/switch src/player/e102 src/player/player \
    src/save/save src/vmu/screen,-noinline)
$(call own,modules/advertise/character_select,-inline=10)
$(call own,modules/stg08/snow_door src/path/curve,-aggressive=2)
# R32_ASMCODE_C's sources take R32_GAME, with R32
$(R32_ASMCODE_C:%.c=build/%.obj) $(R32_ASMCODE_C:%.c=build/stub/%.obj): private GAME := $(R32_GAME)
# -size takes -speed's place: SHC warns when given both
build/modules/b_e101_r/files.obj build/stub/modules/b_e101_r/files.obj build/dc/modules/b_e101_r/files.o: private GAME := $(patsubst -speed,-size,$(GAME)) -optimize=0

# Sega's libraries in US 1.005 and Europe 1.003. Ninja, Shinobi (except the
# sound driver), ADX and MW take -fpu=single -size -macsave=0; Kamui, the
# sound driver, the movie SDK and the C runtime set their own flags below.
# $(call sdk_own,SOURCES,FLAGS) adds FLAGS to SDK for each source (and its
# stub and GCC objects), applied last after any whole-SDK overrides above.
sdk_own = $(foreach s,$1,$(eval build/$s.obj build/stub/$s.obj build/dc/$s.o: private SDK += $2))
SOUND_C  := $(wildcard sdk/shinobi/sd_*.c)
SIZE_C   := $(filter-out $(KAMUI_C) $(SOUND_C) $(R10_C) $(R26_C) $(DONOR_C) sdk/ninja/kmutil_workaround_for_sh_lnk.c,\
	$(wildcard sdk/ninja/*.c sdk/shinobi/*.c sdk/sofdec/*.c))
build/sdk/ninja/njCameraMotion.obj build/dc/sdk/ninja/njCameraMotion.o: SDK += -double=float
build/sdk/ninja/njDebug.obj build/dc/sdk/ninja/njDebug.o: SDK += -double=float
build/sdk/ninja/njGenerateFogDensity.obj build/dc/sdk/ninja/njGenerateFogDensity.o: SDK += -double=float
build/sdk/ninja/njGenerateFogTable3.obj build/dc/sdk/ninja/njGenerateFogTable3.o: SDK += -double=float
build/sdk/ninja/njGetMotion.obj build/dc/sdk/ninja/njGetMotion.o: SDK += -double=float
build/sdk/ninja/njLtSrcs.obj build/dc/sdk/ninja/njLtSrcs.o: SDK += -double=float
build/sdk/ninja/njMem.obj build/dc/sdk/ninja/njMem.o: SDK += -double=float
build/sdk/ninja/njModel.obj build/stub/sdk/ninja/njModel.obj build/dc/sdk/ninja/njModel.o: private SDK += -double=float
build/sdk/ninja/njModelE.obj build/dc/sdk/ninja/njModelE.o: SDK += -double=float
build/sdk/ninja/njModelS.obj build/dc/sdk/ninja/njModelS.o: SDK += -double=float
build/sdk/ninja/njMotLinkSrc.obj build/dc/sdk/ninja/njMotLinkSrc.o: SDK += -double=float
build/sdk/ninja/njMotSrc.obj build/dc/sdk/ninja/njMotSrc.o: SDK += -double=float
build/sdk/ninja/njMotion.obj build/dc/sdk/ninja/njMotion.o: SDK += -double=float
build/sdk/ninja/njMotionE.obj build/dc/sdk/ninja/njMotionE.o: SDK += -double=float
build/sdk/ninja/njMotionS.obj build/dc/sdk/ninja/njMotionS.o: SDK += -double=float
build/sdk/sofdec/adx_dcd.obj build/dc/sdk/sofdec/adx_dcd.o: SDK += -double=float
build/sdk/sofdec/adx_tlk.obj build/stub/sdk/sofdec/adx_tlk.obj build/dc/sdk/sofdec/adx_tlk.o: private SDK += -double=float
# 5.1 R03 ignores -double=float beside -fpu=single, with warning 1302, which
# each of these members' compiles admits: under 5.1 R03 each one's object is
# the same without the flag. The native slice still reads it from the lines
# above (engine/mk/native.mk)
DOUBLE_FLOAT := ninja/njCameraMotion ninja/njDebug ninja/njGenerateFogDensity ninja/njGenerateFogTable3 \
    ninja/njGetMotion ninja/njLtSrcs ninja/njMem ninja/njModel ninja/njModelE ninja/njModelS \
    ninja/njMotLinkSrc ninja/njMotSrc ninja/njMotion ninja/njMotionE ninja/njMotionS sofdec/adx_dcd sofdec/adx_tlk
$(DOUBLE_FLOAT:%=build/sdk/%.obj) $(DOUBLE_FLOAT:%=build/stub/sdk/%.obj): private ADMITTED := 1302 (W) "double=float" option ignored
# sj_mem.c and sj_rbf.c, MW's stream joints, take the SH-4 workaround too,
# as each one's match says. sj_rbf.c's stub object, which
# masks its banner's text, takes it too
build/sdk/sofdec/sj_mem.obj: SDK += -extra=a=400
build/sdk/sofdec/sj_rbf.obj build/stub/sdk/sofdec/sj_rbf.obj: SDK += -extra=a=400
# kmutil_workaround_for_sh_lnk.c is Kamui code built as an SDK member, and
# takes Kamui's flags, KAMUI's but -section's
build/sdk/ninja/kmutil_workaround_for_sh_lnk.obj build/dc/sdk/ninja/kmutil_workaround_for_sh_lnk.o: SDK += -fpu=single -speed -noloop -extra=a=800 -macsave=0
# njCreateLight.c keeps Japan 1.007's route whole, R10 and its flags
build/sdk/ninja/njCreateLight.obj build/dc/sdk/ninja/njCreateLight.o: SDK += -double=float -size -macsave=0 -extra=a=400
# Sound driver members keep their per-file flags and add -fpu=single below.
build/sdk/shinobi/sd_2nd_host_cmd_init_lst.obj: SDK += -macsave=0
build/sdk/shinobi/sd_2nd_host_cmd_send_lst.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_aica_reset_keep.obj: SDK += -speed
build/sdk/shinobi/sd_aica_reset_rel.obj: SDK += -speed
build/sdk/shinobi/sd_drv_init.obj: SDK += -size
build/sdk/shinobi/sd_memblk_cpu_transfer.obj: SDK += -size
build/sdk/shinobi/sd_memblk_dma_transfer.obj: SDK += -size
build/sdk/shinobi/sd_memblk_get_stat.obj: SDK += -size
build/sdk/shinobi/sd_memblk_que_push.obj: SDK += -size
build/sdk/shinobi/sd_memblk_transfer.obj: SDK += -size
build/sdk/shinobi/sd_midi_get_stat.obj: SDK += -size
build/sdk/shinobi/sd_module_open_port.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_cur_adr.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_get_err.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_flg.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_fx_lev.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_pan.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_get_pitch.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_speed.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_total_smp_frame.obj: SDK += -size
build/sdk/shinobi/sd_pstm_get_vol.obj: SDK += -size
build/sdk/shinobi/sd_pstm_open_port.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_play.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_set_base_vol.obj: SDK += -macsave=0
build/sdk/shinobi/sd_pstm_set_pan.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_set_pitch.obj: SDK += -size
build/sdk/shinobi/sd_pstm_set_use_ch.obj: SDK += -macsave=0
build/sdk/shinobi/sd_pstm_stop.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_pstm_stop_all.obj: SDK += -macsave=0
build/sdk/shinobi/sd_set_host_cmd.obj: SDK += -size -macsave=0
build/sdk/shinobi/sd_snd_mem_allocate_bank.obj: SDK += -size
build/sdk/shinobi/sd_snd_mem_get_bank_stat.obj: SDK += -size
build/sdk/shinobi/sd_snd_set_fx_out_prm.obj: SDK += -size
build/sdk/shinobi/sd_snd_set_fx_prg.obj: SDK += -size
# sd_pstm_open_port_mw.c, which US 1.005 adds, takes -size -macsave=0, as
# its Japan twin sd_pstm_open_port.c does, by its rule
build/sdk/shinobi/sd_pstm_open_port_mw.obj: SDK += -size -macsave=0
build/sdk/shinobi/ov_main.obj build/dc/sdk/shinobi/ov_main.o: SDK += -fpu=single -speed -extra=a=c00
# Movie SDK members take per-file flags under 5.1 R03.
build/modules/movie/sdk/cmpint64.obj: SDK += -size
build/modules/movie/sdk/cmptime.obj build/dc/modules/movie/sdk/cmptime.o: SDK += -fpu=single
build/modules/movie/sdk/dct_fz.obj build/dc/modules/movie/sdk/dct_fz.o: SDK += -fpu=single
build/modules/movie/sdk/gsc_gl.obj: SDK += -size
build/modules/movie/sdk/gsc_hn.obj: SDK += -size
build/modules/movie/sdk/gsc_if.obj: SDK += -size
build/modules/movie/sdk/mps_dec.obj build/dc/modules/movie/sdk/mps_dec.o: SDK += -size -fpu=single
build/modules/movie/sdk/mps_get.obj build/dc/modules/movie/sdk/mps_get.o: SDK += -fpu=single
build/modules/movie/sdk/mps_lib.obj build/stub/modules/movie/sdk/mps_lib.obj build/dc/modules/movie/sdk/mps_lib.o: private SDK += -macsave=0 -fpu=single
build/modules/movie/sdk/mpv_bdec.obj build/dc/modules/movie/sdk/mpv_bdec.o: SDK += -fpu=single
build/modules/movie/sdk/mpv_cdec.obj build/dc/modules/movie/sdk/mpv_cdec.o: SDK += -fpu=single
build/modules/movie/sdk/mpv_cmc.obj build/dc/modules/movie/sdk/mpv_cmc.o: SDK += -macsave=0 -fpu=single
build/modules/movie/sdk/mpv_deli.obj build/dc/modules/movie/sdk/mpv_deli.o: SDK += -fpu=single
build/modules/movie/sdk/mpv_err.obj build/dc/modules/movie/sdk/mpv_err.o: SDK += -speed -fpu=single
build/modules/movie/sdk/mpv_frm.obj build/dc/modules/movie/sdk/mpv_frm.o: SDK += -speed -fpu=single
build/modules/movie/sdk/mpv_lib.obj build/stub/modules/movie/sdk/mpv_lib.obj build/dc/modules/movie/sdk/mpv_lib.o: private SDK += -speed -noloop -noinline -fpu=single
build/modules/movie/sdk/mpv_vlc.obj build/dc/modules/movie/sdk/mpv_vlc.o: SDK += -fpu=single
build/modules/movie/sdk/mpvadec.obj build/dc/modules/movie/sdk/mpvadec.o: SDK += -speed -noloop -macsave=0 -fpu=single
build/modules/movie/sdk/mwmng.obj build/stub/modules/movie/sdk/mwmng.obj build/dc/modules/movie/sdk/mwmng.o: private SDK += -extra=a=400 -fpu=single
build/modules/movie/sdk/mwrnv.obj build/stub/modules/movie/sdk/mwrnv.obj build/dc/modules/movie/sdk/mwrnv.o: private SDK += -extra=a=400 -fpu=single
build/modules/movie/sdk/mwsfd.obj build/stub/modules/movie/sdk/mwsfd.obj build/dc/modules/movie/sdk/mwsfd.o: private SDK += -size -macsave=0 -fpu=single
build/modules/movie/sdk/mwsfdsub.obj build/stub/modules/movie/sdk/mwsfdsub.obj build/dc/modules/movie/sdk/mwsfdsub.o: private SDK += -size -macsave=0 -fpu=single
build/modules/movie/sdk/rnv_disp.obj build/dc/modules/movie/sdk/rnv_disp.o: SDK += -size -extra=a=400 -fpu=single
build/modules/movie/sdk/rnv_tex.obj build/dc/modules/movie/sdk/rnv_tex.o: SDK += -extra=a=400 -fpu=single
build/modules/movie/sdk/sfd_adxt.obj build/dc/modules/movie/sdk/sfd_adxt.o: SDK += -fpu=single
build/modules/movie/sdk/sfd_aoap.obj build/dc/modules/movie/sdk/sfd_aoap.o: SDK += -size -fpu=single
build/modules/movie/sdk/sfd_buf.obj build/dc/modules/movie/sdk/sfd_buf.o: SDK += -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_lib.obj build/stub/modules/movie/sdk/sfd_lib.obj build/dc/modules/movie/sdk/sfd_lib.o: private SDK += -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_mps.obj build/dc/modules/movie/sdk/sfd_mps.o: SDK += -fpu=single
build/modules/movie/sdk/sfd_mpv.obj build/dc/modules/movie/sdk/sfd_mpv.o: SDK += -size -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_ply.obj build/stub/modules/movie/sdk/sfd_ply.obj build/dc/modules/movie/sdk/sfd_ply.o: private SDK += -size -fpu=single
build/modules/movie/sdk/sfd_set.obj build/dc/modules/movie/sdk/sfd_set.o: SDK += -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_tim.obj build/stub/modules/movie/sdk/sfd_tim.obj build/dc/modules/movie/sdk/sfd_tim.o: private SDK += -size -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_trn.obj build/dc/modules/movie/sdk/sfd_trn.o: SDK += -size -macsave=0 -fpu=single
build/modules/movie/sdk/sfd_vom.obj build/dc/modules/movie/sdk/sfd_vom.o: SDK += -size -fpu=single
build/modules/movie/sdk/sjrbf_gl.obj: SDK += -size -macsave=0
# sfd_pl2.c, sj_uni.c and muldiv.c, which US 1.005 adds, by their rules.
# muldiv.c's UTY_MulAbDivC is 160 bytes in US, as -fpu=single compiles it;
# without it, 172 with an FPSCR switch
build/modules/movie/sdk/sfd_pl2.obj build/dc/modules/movie/sdk/sfd_pl2.o: SDK += -fpu=single
build/modules/movie/sdk/sj_uni.obj build/dc/modules/movie/sdk/sj_uni.o: SDK += -size -extra=a=400 -macsave=0 -fpu=single
build/modules/movie/sdk/muldiv.obj build/dc/modules/movie/sdk/muldiv.o: SDK += -fpu=single
build/src/system/thread.obj: SDK += -speed
build/src/draw/action.obj build/dc/src/draw/action.o: SDK += -double=float -size -macsave=0 -extra=a=400
build/src/draw/action_link.obj build/dc/src/draw/action_link.o: SDK += -double=float -size -macsave=0 -extra=a=400
# The C runtime builds with 5.1 R03 under RUNTIME, except five double-precision
# members that omit -fpu=single.
build/sdk/runtime/_duchek.obj build/dc/sdk/runtime/_duchek.o: RUNTIME := $(SHCFLAGS)
build/sdk/runtime/_log10.obj build/dc/sdk/runtime/_log10.o: RUNTIME := $(SHCFLAGS)
build/sdk/runtime/_unpack.obj build/dc/sdk/runtime/_unpack.o: RUNTIME := $(SHCFLAGS)
build/sdk/runtime/_xti.obj build/dc/sdk/runtime/_xti.o: RUNTIME := $(SHCFLAGS)
build/sdk/runtime/_xtostr.obj build/dc/sdk/runtime/_xtostr.o: RUNTIME := $(SHCFLAGS)
# The runtime members in events/shared/sdk/ take the C runtime's flags, and
# 5.1 R03 as it does: so _fmtin.c's code is US 1.005's size, 0xe80 bytes
build/events/shared/sdk/%.obj: GAME := $(RUNTIME)
# These SDK members link code, constants, data and bss into PSG, CSG, DSG and
# BSG, and Shinobi's others into SHC's P, C, D and B
build/sdk/ninja/%.obj build/stub/sdk/ninja/%.obj: private SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG
# njTexLoad_ holds its bss in BSG32, so njTexLoad.c's -section is set here,
# in place of the one the other Ninja members add, with SDK whole: sdk_own
# adds its library's flags after
build/sdk/ninja/njTexLoad.obj build/stub/sdk/ninja/njTexLoad.obj: private SDK := $(SDK) -section=p=PSG,c=CSG,d=DSG,b=BSG32
# Kamui members take KAMUI, except tactrl_kamui_lib.c (5.1 R03) and
# kmglobal_kamui_lib.c (R32), which take R32_GAME.
JAPAN_KAMUI_C := $(filter sdk/ninja/tactrl_kamui_lib.c $(R32_KAMUI_C),$(KAMUI_C))
$(patsubst %.c,build/%.obj,$(filter-out $(JAPAN_KAMUI_C),$(KAMUI_C))) \
	$(patsubst %.c,build/stub/%.obj,$(filter-out $(JAPAN_KAMUI_C),$(KAMUI_C))): \
	private GAME := $(KAMUI) -section=p=PSG,c=CSG,d=DSG,b=BSG
$(JAPAN_KAMUI_C:%.c=build/%.obj) $(JAPAN_KAMUI_C:%.c=build/stub/%.obj): private GAME := $(R32_GAME) -section=p=PSG,c=CSG,d=DSG,b=BSG
build/sdk/sofdec/%.obj build/stub/sdk/sofdec/%.obj: private SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG
# sg_dpldr.c, which US 1.005 adds (ntLDBrowser, main's way out to the Dream
# Passport browser), links into PSG and CSG: its code at 0x8c644d98, after
# mwsfdini.c's, and its two strings at 0x8c66d02c, after adx_tlk2.c's
build/sdk/network/sg_dpldr.obj build/stub/sdk/network/sg_dpldr.obj build/dc/sdk/network/sg_dpldr.o: private SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG -fpu=single
# but adx_fini.c and adx_fs.c link into P, C, D and B in US 1.005: their code
# lies at 0x8c10da8c and 0x8c10c10c, among the runtime's, and adx_fs.c's
# banner in C at 0x8c160134. SDK whole, in place of the -section above
build/sdk/sofdec/adx_fini.obj build/stub/sdk/sofdec/adx_fini.obj \
	build/sdk/sofdec/adx_fs.obj build/stub/sdk/sofdec/adx_fs.obj: private SDK := $(SDK)
# Of Shinobi's members, SG's link into PSG and its others into P. In US
# 1.005 mpdrv.c, pdvib.c, pdvibmx.c, sybtcfg.c and the vms*.c members link
# into PSG, CSG, DSG and BSG, where Japan 1.007's linked into P, C, D and B,
# and sg_syCbl.c and sg_syrtc.c into P, C, D and B: in 1ST_READ.BIN each one's
# code, constants, data or bss lies in the other family's section.
# sg_syBrd.c, which US 1.005 adds,
# lies in P, after sg_syrtc.c's code, and kbcfgini.c, which it adds too, in
# PSG, its kbCfgIni at 0x8c603b84, between vmsutil.c's code and fm.c's. So do
# kdapi.c, mpapi.c, rfiber.c, syhw.c, vmsfib.c and vmsio.c, whose code lies in
# PSG (syhw.c's at 0x8c6024d0, kdapi.c's at 0x8c646024), and mpgbl.c, which has
# no code, its constants after mpdrv.c's in CSG at 0x8c6724c4
SG := _0sbver fm fmcrc gdDec gdctl gdfs gdfsdir gdfshn gdfsif kbcfgini kdapi lcd \
      lcdvms mpapi mpdrv mpgbl njpad pd_kbd pdmain pdvib pdvibmx rfiber sg_fhref \
      sg_flcommon sg_playtime sg_rdalahd sg_syb2 sg_sybt sg_sycf sg_syfb \
      sg_userflag sg_userhis sh4tmr syCache syChain syIntCtrl syMalloc sySq \
      sybtcfg syhw vms_rw vmsapi vmscmd vmsfib vmsio vmsphys vmsutil
$(SG:%=build/sdk/shinobi/%.obj) $(SG:%=build/stub/sdk/shinobi/%.obj): SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG
build/sdk/shinobi/sd_%.obj build/stub/sdk/shinobi/sd_%.obj: private SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG
# A library's handle lies in DSGLH: ov_main.c's handle is all its data, and
# the GD file systems and the movie middleware put theirs there by #pragma
# section LH under d=DSG
build/sdk/shinobi/ov_main.obj: SDK += -section=p=PSG,c=CSG,d=DSGLH,b=BSG
build/modules/movie/sdk/%.obj build/stub/modules/movie/sdk/%.obj: private SDK += -section=p=PSG,c=CSG,d=DSG,b=BSG
# The libraries' flags go last, after each line above that sets a member's
# SDK whole
$(call sdk_own,$(SIZE_C:%.c=%),-fpu=single -size -macsave=0)
$(call sdk_own,$(SOUND_C:%.c=%),-fpu=single)
