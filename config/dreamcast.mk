# make dc's composition of the Dreamcast port: the C its link takes in
# place of a source, the C it adds to an image, and the output sections
# of an image's data it starts on the operand cache's size. make reads it
# through dc.mk for DC_GOALS alone, and no SHC object depends on it.
# GCC compiles each source here under config/gcc.mk's flags, with no float
# pass (PORTS.md#shcs-c-under-gcc)

# DC_REPLACED, the C that replaces a source at the link, each as P.src:C,
# P.src a .src file, or P.c:C, P.c one of ASMCODE's or DC_ABSENT's. C
# compiles to build/dc/P.o, the object P.src would assemble to or P.c
# compile to, which the source's image links in its place. SA1's model
# draws, whose layer, of NONMATCHING_C, includes the Dreamcast engine's
# model walk, and the engine's drawers of sprite_draw_3d's sprites and
# njSprite's
DC_REPLACED := src/draw/model.src:src/draw/model.c src/draw/sprite.src:engine/dc/sprite.c \
    sdk/ninja/njSprite.src:engine/dc/njSprite.c
# Ninja replacements on SH4ZAM (matrix copies/products/turns/inverse,
# njCalcVector, njFraction, njPointCameraInterest, njSetCamera, vector ops)
NINJA_ZAM := njAddVector njCalcVector njFraction njGetMatrix njInvertMatrix njMultiMatrix njOuterProduct \
    njPointCamereInterest njRotate njRotateX njRotateXYZ njRotateY njRotateZ njRotateZXY njSetCamera njSetMatrix \
    njSubVector njUnitMatrix
DC_REPLACED += $(foreach f,$(NINJA_ZAM),sdk/ninja/$f.c:engine/dc/ninja/$f.c)
# The game's vector, angle and color math, and its collision meshes' pools
# and searches, on SH4ZAM
DC_REPLACED += src/system/math.src:engine/dc/math.c src/collision/mesh.src:engine/dc/mesh.c
# DC_ABSENT, the C sources an AICAFLOW build links nothing of: the SDK's
# sound library, in whose place AICAflow has the sound processor
# (engine/dc/aicaflow/aicaflow_sound.h), and the middleware's sound ports,
# in whose place engine/dc/aicaflow/mw_afx.c has AICAflow's streams. Each
# compiles engine/dc/aicaflow/absent.c, which holds nothing, to its own
# object, so its image's tables still find the object and the image takes
# none of the library's code or buffers. Without AICAFLOW there are none
ifneq ($(AICAFLOW),)
DC_ABSENT := $(sort $(wildcard sdk/shinobi/sd_*.c)) sdk/sofdec/mw_sdcs.c
DC_REPLACED += $(DC_ABSENT:%=%:engine/dc/aicaflow/absent.c)
endif

# DC_ADDED, the C an image adds, each as IMAGE:C. C compiles to
# build/dc/C.o, which IMAGE links after its sources', in this order. The
# Dreamcast engine's readout, 16:9 and frame owner, which takes Kamui's
# frame, then compilers.mk's NONMATCHING_C but the C DC_REPLACED
# names: the game's frame end, its toggles and curtain, split frame and
# skip, which the game reaches through its guards
DC_ADDED := 1st_read:engine/dc/overlay.c 1st_read:engine/dc/wide.c 1st_read:engine/dc/owner.c \
    1st_read:engine/dc/crash.c 1st_read:engine/dc/sh4zam_splash.c 1st_read:engine/dc/unfused.c \
    1st_read:engine/dc/turn.c 1st_read:engine/dc/xmtrx.c \
    $(patsubst %,1st_read:%,$(filter-out $(foreach r,$(DC_REPLACED),$(word 2,$(subst :, ,$r))),$(NONMATCHING_C)))
# With AICAFLOW, the main executable adds AICAflow's Shinobi layer, the
# stand-ins for the SDK's sound library and the middleware's sound ports
# (engine/dc/aicaflow), and AICAflow's SH4 library, each source of it by
# the file under lib/ that includes it from the checkout
ifneq ($(AICAFLOW),)
DC_ADDED += $(patsubst %,1st_read:engine/dc/aicaflow/%.c,aicaflow_shinobi aicaflow_sound fx mw_afx sfx \
    $(addprefix lib/,allocator bank dma dsp_scene flow instance ipc scene stream codec firmware))
# and ADVERTISE adds AICAflow's splash (engine/dc/aicaflow/splash.h): its
# picture, and AICAflow's sound for it, with the sound's bank and flow, the
# DSP presets it calls and the builder they are made with. It adds SH4ZAM's
# splash too, which the main executable has no room for: there, dc.mk
# compiles engine/dc/sh4zam_splash.c to nothing. It adds the runtime's exp
# and pow as well (engine/dc/aicaflow/runtime), which only the splash calls,
# through engine/dc/aicaflow/include/math.h: with its own, ADVERTISE imports
# none of them, and the main executable's link leaves them out
DC_ADDED += $(patsubst %,advertise:engine/dc/aicaflow/%.c,splash lib/splash_audio lib/splash_assets lib/dsp_prefabs lib/dsp \
    sh4zam_splash) $(patsubst %,advertise:engine/dc/aicaflow/runtime/%.c,_in_exps _in_pows _in_logs _i_ldes powf consts)
endif

# DC_STARTS, the output sections of its data, of .rodata, .data and .bss,
# joined by commas, that each image whose tables place code starts on the
# 16 KB of the SH-4's operand cache, as tools/spec.py's --starts takes
# them, so that no change to the size of what the link lays ahead of one
# moves its data to another set of the cache. An image that starts .data
# links its content first. An image's kernel table can name its own, or
# none where its load area has no room. Empty, only the tables start any
DC_STARTS := .rodata,.data,.bss
