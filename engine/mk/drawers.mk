# The Dreamcast drawers' test: the easy walk's sends, engine/dc/sa1/easy.h,
# which make dc compiles into Ninja's easy draws

# engine-test runs engine/tests/easy_sends.c where tools/sh4zam holds
# SH4ZAM's headers, which the walk includes and make dc fetches: the walk's
# sends as they stand, built for the host over the slice's prelude, into a
# store queue of the test's own, with no product fused into a sum, where make
# dc may fuse one. As make dc's, the compile sets no errno, so SH4ZAM's
# software FSRRA, 1 over sqrtf, runs the host's square root instruction and
# needs no C library's sqrtf. The test reads engine/tests/host/easy_batch.h
# for the walk's batch.h, whose kernels no host compiles. The compiler is
# the slice's clang, whose sanitizer ends the run at C the standard leaves
# undefined, an offset from a null pointer among it. The sanitizer traps
# there, and the test catches the trap and names its case, so the test links
# no runtime of the sanitizer's and engine-test needs no more of clang than
# the slice does. The walk casts a pointer to 32 bits where it opens a
# polygon, which no send does, so the rule turns those two warnings off. The
# compile's -MD lists each header it reads in a .d file, SH4ZAM's and the
# SDK's among them, which -MMD would leave out as the system's
DRAWERS_SH4ZAM := $(wildcard tools/sh4zam/fetched.txt)
build/engine/tests/easy_sends: engine/tests/easy_sends.c engine/dc/sa1/easy.h $(NATIVE_PRELUDE) $(DRAWERS_SH4ZAM) \
		engine/mk/drawers.mk $(ENGINE_CLANG)
	$(Q)mkdir -p $(@D)
	$(Q)$(NATIVE_CC) -std=gnu17 -O1 -g -ffp-contract=off -fno-math-errno -Wall -Wextra -Werror -Wno-pointer-to-int-cast \
		-Wno-int-to-pointer-cast -fsanitize=undefined -fsanitize-trap=undefined -DNONMATCHING $(REGION_CPP) \
		-include engine/native/prelude.h -isystem tools/sh4zam/include -idirafter sdk/include -I$(ENGINE_INCLUDE) \
		-Iengine/sa1 -Iengine/dc -I. -MD -MP -MF $@.d -o $@ $<
-include build/engine/tests/easy_sends.d
engine-test: engine-drawers
engine-drawers: $(if $(DRAWERS_SH4ZAM),build/engine/tests/easy_sends)
	$(Q)$(if $(DRAWERS_SH4ZAM),build/engine/tests/easy_sends)
	@$(call status,drawers,$(if $(DRAWERS_SH4ZAM),the easy walk's sends,no SH4ZAM under tools/sh4zam$(comma) \
		which make dc fetches: the easy walk's sends go unrun))
.PHONY: engine-drawers
