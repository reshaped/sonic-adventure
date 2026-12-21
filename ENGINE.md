# Engine

The [GCC build](GCC.md) and [PC port](#native-game) run the same game code. On Dreamcast the engine draws the game. On PC it also handles input, storage, sound and resources.

## Follow a frame

1. [`main`](src/main.c) services the audio streams. Unless a memory card notice has control, `game_mode_step` hands play to the current mode. Emerald Coast runs `stage_step_action`. Station Square runs `stage_step_field`.
2. [`stage_run_step`](src/stage/stage.c) reads the pads, yields to the game’s threads, runs the [tasks](src/system/task.c), checks collisions and updates particles. A normal 30 fps frame does this twice.
3. Tasks can draw as they run. [`present.c`](src/system/present.c) keeps enough of the first step’s draws to put together a second picture. The [Dreamcast](#drawing) sends geometry to PowerVR. The [PC port](#pc-rendering) records the scene for Vulkan.
4. Back in `main`, the game updates the memory card and, between saves, the VMU display. It sends queued sound commands and calls [`frame_wait`](src/system/frame.c). [`frame_end`](src/system/pace.c) requests the aspect ratio and frame rate for the next frame.

## Source boundaries

| Part | Responsibility | Source |
|---|---|---|
| Game | Tasks, collision, animation, camera, drawing decisions and game state | `src/`, `sdk/`, `modules/`, `events/` |
| Game adapter | Translates SA1's calls and data into engine records | `engine/sa1/` |
| Core | C ABI, arenas, handles and events | `engine/include/`, `engine/runtime/` |
| Play math | SH-4 arithmetic that affects game logic | `engine/numeric/` |
| Dreamcast | PowerVR submission, rendering, presentation and frame pacing | `engine/dc/` |
| PC | Vulkan rendering, SDL3, input, sound and storage | `engine/pc/` |
| Native runner | Compiles the game's C for a host and loads its programs | `engine/native/`, `engine/tools/` |

The game reaches the engine through [`sa_engine.h`](engine/include/sa_engine.h) and SA1's [`sa_sa1.h`](engine/sa1/sa_sa1.h). On Dreamcast it also uses the headers and model walk under [`engine/dc/`](engine/dc). Where [`config/dreamcast.mk`](config/dreamcast.mk) replaces a source, callers still use the original game, Ninja or Kamui function names. The scheduler and task memory belong to the game.

The Dreamcast sends draws immediately through inline, game-specific adapters and doesn't link the C++ runtime core. The PC links the core and a backend, converting the game's draw calls into resources and records.

[`boundary.py`](engine/tests/boundary.py) restricts includes and symbol references between the runtime, backends, adapter, game and numeric library. [`config/parts.txt`](config/parts.txt) classifies each source by part and by play or presentation; [`tools/parts.py`](tools/parts.py) feeds those rows to the boundary, make and rules tests.

The runtime core and PC backend use C++17 without exceptions or RTTI. Compiling the game's C as C++ would change its language rules; `extern "C"` changes only linkage.

## C ABI

[`sa_engine.h`](engine/include/sa_engine.h) defines version 0 of the ABI. Clients build against headers from the same revision. The header compiles as C17 and C++17, with no C++ class, template, reference or exception.

The ABI uses two kinds of data:

- A **record** may cross a process or machine boundary. It uses fixed-width integers and 32-bit floats, with a defined little-endian layout, natural scalar alignment, a size divisible by four and no pointers.
- A **descriptor** passes memory within one process. It may contain pointers and is never written as a portable record.

The header asserts record layouts. `make engine-test` compiles the ABI as C and C++, and for SH-4 when the cross-compiler is available.

### Results and handles

Calls that can fail return `sa_result`. `SA_OK` (0) means success. `SA_EMPTY` (1) means there’s no event or pad sample to take. Negative values report errors.

A failing call doesn't retain a new handle or open a picture or scene, though it may have written part of an output, shown a due picture or posted events. Read outputs only after `SA_OK`, and poll events after any result.

| Result | Meaning |
|---|---|
| `SA_ERR_INVALID` | Invalid arguments, record values or call order |
| `SA_ERR_HANDLE` | Null, released, wrong-kind or otherwise invalid handle |
| `SA_ERR_FULL` | A fixed-capacity store has no room |
| `SA_ERR_UNSUPPORTED` | The backend lacks the service or mode |
| `SA_ERR_VERSION` | The client's ABI version or descriptor size does not match |
| `SA_ERR_IO` | Storage failed |
| `SA_ERR_MISSING` | The requested name isn't in storage |

A 32-bit handle packs its kind, slot and generation. Releasing it invalidates it immediately. Reusing the slot advances the generation, which wraps after 255 reuses.

The ABI takes no callbacks from the game. The game polls events and runs its own scheduler. Call each engine from a single thread.

## Memory and lifetimes

The client calls `sa_engine_memory` to size the memory block it supplies at creation. The runtime partitions it into bounded arenas, handle tables and event storage; none grows afterward. Platform allocations are separate: Vulkan may allocate device memory, textures, pipelines and staging buffers as resources are created or first used.

| Data | Lifetime |
|---|---|
| A draw's matrix and shade | Copied during its call |
| An asset supplied to `sa_resource_create` | Borrowed until `SA_EVENT_RETIRED` |
| Procedural vertices supplied to `sa_present_copy` | Copied into the picture's arena until it retires |
| A scene's part or lighting | Copied when supplied; kept until its scene or relevant resources end |
| A game's geometry passed to `sa_present_live` | Consumed during the call on Dreamcast; copied by SA1's adapter on PC |
| GPU resources | Reused only after the last picture reading them has completed |

A picture can outlive the task that drew it: deleting a task doesn't erase draws already submitted. Releasing a resource prevents new uses of its handle, while earlier pictures borrowing it keep it alive until they retire.

With a display rate set, the PC backend waits one picture longer to retire released resources so it can still draw with them between game pictures. If no next picture will come, `sa_pc_retire` waits for pictures already begun, drops the kept scene and retires released resources.

Each backend declares its borrowing rule: Dreamcast uses `SA_BORROW_CALL`, and PC uses `SA_BORROW_PICTURE` (SA1's adapter copies live geometry before returning, keeping that copy until the picture retires). The engine refuses an overfull arena, event ring or resource table rather than silently growing a bound or dropping a promised operation.

## Numbers

### SH-4 arithmetic

The [GCC build](GCC.md#floats) uses fast math and [SH4ZAM](GCC.md#sh4zam-and-the-runtime) for gameplay and drawing. Sometimes the sign of a rounding error decides which way Sonic turns.

Take the Z component of a collision normal. Two equal products should cancel. Fusing one multiply with the subtraction can leave a tiny remainder whose sign the game reads. [`polygon_normal_unfused`](engine/dc/unfused.c) rounds both products before subtracting.

### PC arithmetic

[`recorder.c`](src/progress/recorder.c) records controller input. It never records where Sonic ended up. A single rounding difference during playback can put him on the other side of a collision.

The PC port uses [`play_math.h`](engine/numeric/play_math.h) for the SH-4 arithmetic that affects play. It covers `FTRV`, `FIPR`, `FSCA`, `FSRRA`, `FMAC`, conversions, comparisons and scalar operations under the game’s rounding mode. Drawing can use host arithmetic.

[`math.c`](engine/numeric/math.c) is the reference. The game links [`fast.c`](engine/numeric/fast.c), which uses integer arithmetic, tables and bounded approximations. Both work independently of the host FPU state. `SA_NUMERIC_CONSOLE` selects the console’s rules for denormals, NaN payloads, `FIPR`, `FTRV`, `FSCA` and `FSRRA`. `make pc` uses the default rules.

## Visibility

A dash panel only advances its animation while the game thinks it’s on screen. The visibility test belongs to the game. The renderer gets a separate decision about whether to draw it.

This distinction also matters for [widescreen](#169). Some tasks call `rand()` only when in view. Widening the game’s visibility test can change the next random number the game sees.

## Dreamcast

The [GCC build](GCC.md) replaces selected assembly and SDK routines listed in [`config/dreamcast.mk`](config/dreamcast.mk). [`batch.h`](engine/dc/batch.h) handles batched projection, dot products, lighting and store-queue output. Ninja and Kamui still own the state and services the game uses.

### Drawing

| Drawing path | Implementation |
|---|---|
| Basic models and land | [`engine/dc/sa1/model.c`](engine/dc/sa1/model.c) |
| Game sprites | [`engine/dc/sprite.c`](engine/dc/sprite.c) |
| Ninja sprites | [`engine/dc/njSprite.c`](engine/dc/njSprite.c) |
| Easy models | [`engine/dc/sa1/easy.h`](engine/dc/sa1/easy.h) |
| Screen polygons, lines and text | Format-specific drawers under `engine/dc/sa1/` |
| Vector and matrix operations | `engine/dc/ninja/`, [`math.c`](engine/dc/math.c) |
| Collision mesh operations | [`mesh.c`](engine/dc/mesh.c) |

The model walk, sprites and screen draws submit PowerVR geometry immediately during the call. The model walk caches baked land-model palette entries across pictures (keyed by model address and light), clearing the cache when a new land loads or the cache fills.

The adapters are inline because indirect calls and pointer loads for Ninja state cost 91 to 393 cycles per draw in the SH-4 model ([`live.h`](engine/dc/sa1/live.h)). Adapters read game state via original symbols and call the drawing kernels directly; format-specific headers keep incompatible drawers out of the same object. The batch kernels take raw points, colors and matrices with no dependency on SA1 tasks or Ninja types.

### Submission

Kamui owns the frame in the retail image. [`owner.c`](engine/dc/owner.c) replaces `kmRender`, `kmFlipFrameBuffer` and `kmResetPointer` (including their interrupt handling) while keeping Kamui's texture management, DMA, vertex buffers and register helpers. The replacements preserve visible statistics and callback order. `owner.c` refuses `kmRenderDirect` and the two render-to-texture calls, which the game never reaches.

The opaque list streams directly to the tile accelerator as the game writes it; buffered lists submit in the game's order at the end of the picture.

### 16:9

The Dreamcast still draws 640 × 480 pixels. The game shows a third more of the world horizontally and relies on a widescreen display to stretch the picture back into shape. Ninja’s projection aspect stays the same. The view test widens, and 2D elements scale about the center or an edge so full-screen covers still reach the corners.

Attract demos and recordings stay in 4:3 to keep the [random sequence](#visibility) intact. [`wide.c`](engine/dc/wide.c) draws the side bands. The PC adapter follows the same rules.

### 60 fps

[`stage_start`](src/stage/stage.c) calls `frame_pacing_init(2, 2)`. That’s two vertical blanks and two steps of play for one picture. With [60 fps enabled](README.md#controls), [`present.c`](src/system/present.c) can draw a picture for each step.

The first picture uses step 0’s draws. The second combines step 1’s draws with the ones it still needs from step 0. Drawing twice gets tricky when the same function moves an object, draws it and plays a sound.

#### Drawing twice

The presenter saves the random state, object work, player motion, records and shapes. Objects can [register extra bytes](src/system/port.h) to restore, as Kiki and the floating item box do. During a redraw, calls to register collisions, spawn particles and play sounds have no effect. Callbacks that change other game state restore it themselves.

| Object | What the second picture needs |
|---|---|
| Draws before moving | Restore position, rotation and scale from the start of its last step. Restore timers and work variables if the object left them alone before drawing |
| Has no draw callback | Draw on step 1 in the task itself, as Sky Deck’s aircraft do |
| Advances once per frame | Interpolate position or angles halfway between updates. Keep the original values on a jump or reset |
| Moves as a group | Store each member’s first position and facing outside the game heap, as Emerald Coast’s school of fish does |

Watch the hundredths on the timer. The HUD redraws after step 0 even when the [task table is full](engine/tests/present.c).

#### When the game draws one picture

[`pace.c`](src/system/pace.c) requests 60 fps during play and the fade into play, on a 60 Hz display with two steps and two blanks per frame. PAL 50 Hz needs an extra step on some frames. Twinkle Circuit, Sky Chase, Chao gardens and races keep their original pacing.

The presenter waits for several frames with time to spare. A late frame, a pending bitmap upload or a full draw buffer can bring it back to one picture. [Display timing](#display-timing) shows which pictures actually reached the screen.

Individual objects can still animate at 30 fps. Chaos 4’s water texture and the Leon’s tail do. A swarm too large for its store skips interpolation. Objects with children, a mode change or no free rewind slot normally draw at their final state. The rewind store appears as `REWINDS` in the `PEAK` readout.

If the camera moved only on the previous frame’s later steps and stays still on step 0, objects that usually draw themselves on step 1 fall back to a callback or recorded draws. With neither, they miss that picture.

### The readout

Hold **L + R** and tap **Up** once for FPS, twice for frame times. On Dreamcast, two more presses show cache counters and per-task times. The next press turns the readout off. [`task.c`](src/system/task.c) collects timings only while `TASKS` is open.

[Dreamcast](engine/dc/overlay.c) and [PC](engine/sa1/overlay.c) count game pictures over at least half a second. The PC readout excludes extra pictures the renderer interpolates or repeats. On Dreamcast the number counts pictures sent for display. To see which pictures made it, [record the display timing](#display-timing).

### Startup logos

After Sega’s logo, [`sh4zam_splash.c`](engine/dc/sh4zam_splash.c) unpacks a PRS-compressed bitmap into a `syMalloc` buffer and frees it before the logo sequence resumes. Press Start to skip it. In an [AICAflow build](GCC.md#aicaflow) the splash lives in `ADVERTISE.PRS` to save space in the main executable.

### Display timing

`make dc-pictures` builds a disc that records which pictures reach the display. A frame can submit both pictures and still miss a blank. The normal disc omits the recorder.

1. Run `python3 tools/pictures.py --locate build/dc/link/1st_read/final.elf` on the build you booted. It prints a debugger command to dump the 2,104 bytes of `owner_pictures`. Use the CPU's cached view.
2. Once the stage settles, write **8** to the first 32-bit word. At the end of step 0 the recorder clears both histories and the totals, then records that step. Pictures in flight keep their numbers.
3. Dump the range at two checkpoints and run `python3 tools/pictures.py --since start.bin end.bin`. Both dumps must come from one continuous recording. A picture requested before the first dump can reach the display between dumps. The longest hold run covers the whole recording.
4. Run `python3 tools/pictures.py end.bin` for totals and the last 32 foreground and 64 interrupt events. Earlier 1,932-byte dumps contain only the events. If the debugger stopped during an update, let it finish and dump again.

The first word also controls when recording stops.

| Stop on | Keep history | Restart first |
|---|---|---|
| Presenter refusal with a known reason | 1 | 9 |
| Display hold at 60 fps | 2 | 10 |
| Either | 3 | 11 |

A stop sets the word to 4 and ends the current hold run. Write 0 to start a new recording at the next step 0. Neither the totals nor the history span the gap. `--since` rejects dumps from different recordings.

#### Reading the trace

Compare completed selections per blank and per display check on the same route, with the same inputs, camera and display mode. Repeat with the recorder and task timings off to check whether either changed the frame rate.

* **Before submission.** `step` counts simulation steps. `request` at `kmRender` assigns a picture number. For a frame that stayed at one picture, [the presenter](src/system/present.c) reports the first reason. Check the CPU budgets (`first`, `second`) and GPU budget (`pvr`) separately. A submitted pair can still run late.
* **At a hold.** The owner samples the hardware after timeout handling and before starting another render. `TA` means the tile accelerator was busy, `queued` means a slot had finished its lists and awaited rendering, and `render` means the renderer was busy. At 30 fps a busy slot can prevent the display check from looking for a completed slot.
* **At selection.** Each blank after field and countdown skips either holds the previous picture or selects a slot. Only the first selection of a completed render counts. The report separates overflows and slots without a fresh render end (`unfinished`).

Follow the picture number from request through lists, render and selection. Age is in timer ticks, about 13,034 per blank at 60 Hz. Compare events less than half the timer’s wraparound interval apart. Equal timestamps across histories leave their order unknown.

`render end pending` means one interrupt delivered a blank and a render end. At 60 fps the owner keeps the slot busy even on the timeout blank. The [slot test](engine/tests/owner_slots.c) shows the next blank selecting the picture and starting the queued render. Stopping on the hold hides the finish, so leave recording on to see both events. At 30 fps the owner follows Kamui's timeout order.

### Crash screen

[`crash.c`](engine/dc/crash.c) writes 3 by 5 glyphs directly into the displayed frame buffer one video-memory word at a time, allowing exception, interrupt and vblank handlers to draw reports without calling the renderer.

**Reading a report**

Every report shows the cause, `PC`, `SR`, `SP`, game mode, stage and act. The caller list comes from a stack scan. It can include return addresses from calls that have already finished.

- Crashes and explicit stops show `VBLANK PC`, the last program counter interrupted by vblank.
- Crashes also show `PR`, `R0`–`R14` and a cause such as `ADDRESS ERROR ON A READ`. Check the `SP` line for the fault address, `FPSCR` on an FPU fault, the trap number for `TRAPA` or the system bus status words for an IRL interrupt.
- Hang reports include `PR` when the watch can read it from Shinobi’s outer interrupt frame.

**Exceptions and interrupts**

`syIntInit` installs `syIntBrkRteRte` for event codes `0x40` through `0x800`. That [default handler](sdk/shinobi/syIntIsr.src) restores the saved registers, sets `SR.BL` and jumps to `H'AC000010`. With `SR.BL` set, neither hang watch can fire.

`sbInitSystem` calls `crash_install`, which places a trampoline over each of Shinobi’s three VBR stubs for general exceptions, TLB misses and interrupts.

- If the default handler is still installed, the crash screen enables the FPU with the game’s `FPSCR`, switches stacks, draws the report and halts. This covers address errors, illegal instructions (including delay slots), `TRAPA`, FPU and FPU-disabled exceptions, user breaks, TLB exceptions and unhandled interrupts. The MMU stays off.
- If the game installed a handler, the trampoline passes control to Shinobi’s original stub after 25 extra instructions. It preserves every entry register except `DBR` (used to hold `R0`) and `SR.T` (saved in `SSR`). The stub reads neither. Kamui’s level-6 vblank chain and Shinobi’s level-4 bus handler for the GD drive, Maple and G2 DMA keep running.

[`test_crash.py`](tests/test_crash.py) runs the trampolines and entry code in an SH-4 model for each event code at all three vectors and checks the cause names.

**Explicit stops (`port_stop`).** On Dreamcast, `port_stop` draws the report and halts when a required game program or stage/character/demo data file fails to open, size or read (`loader_failed`; see [`loader.h`](src/system/loader.h) and [`must_load.h`](src/system/must_load.h)), including sector read errors after opening. An open lid or changed disc still returns to the boot ROM—except when `gdFsStopRd` cannot cancel an active read, because the drive still owns the destination buffer. On PC, `port_stop` prints the failure and exits with status 2 ([`runner.c`](engine/native/runner.c)).

**Hang watches.** Two watches detect stalls without halting the game (so a report can appear over a slow load that later recovers):

| Watch | Mechanism | Behavior |
|---|---|---|
| **Vblank watch** | Joins the vblank chain after the first frame ends; counts vblanks without a frame end or flip request | Draws at 1,800 vblanks (30 s at 60 Hz) and redraws every 30 vblanks. Reads `PR` and `R0`–`R14` from Shinobi's pushed vblank frame, lists the last four distinct interrupted PCs on `SEEN` (newest first), and prints `IN A HANDLER OVER <PC>` if vblank preempted another interrupt handler (such as a level-4 handler after lowering its mask) |
| **TMU2 stall watchdog** | Priority-15 1 Hz timer interrupt (`stall_tick`) armed on the first observed vblank; TMU1 belongs to [`timer.c`](src/system/timer.c), and `sbExitSystem` disarms TMU2 via `crash_stop` | Fires after 10 seconds without a vblank, even when interrupts are masked at levels 1 through 14 (including inside Kamui's level-6 vblank handler or Shinobi's level-4 bus handlers), catching masked hangs that vblank alone cannot see |

Both watches need interrupts. A loop with `SR.BL` set or the interrupt mask at level 15 blocks both. An exception with `SR.BL` set, as in Shinobi’s stubs or the crash screen’s entry code, triggers a manual reset into the boot ROM.

The sound CPU runs independently. Audio can keep looping while the SH-4 stalls, so a frozen picture with repeating sound and no report can’t tell you which of those cases occurred.

## Native game

[`make pc`](TESTING.md#pc-and-engine) builds the PC port from the Japanese disc on x86-64 Linux. Clang compiles the [shared game C](GCC.md#switches) to LLVM IR, leaving out SH-4 instructions and Dreamcast draw submissions.

| Tool | Responsibility |
|---|---|
| [`marks.py`](engine/tools/marks.py) | Keeps 32-bit pointers in records whose layout the game depends on |
| [`refs.py`](engine/tools/refs.py) | Lowers marked pointer operations that the host backend can't select directly |
| [`tools/floats.py`](tools/floats.py) | Reproduces SHC's constants and floating-point expressions |
| [`asm2c.py`](engine/tools/asm2c.py) | Translates selected shipped SH-4 assembly to C over a register model and play math |

The native runtime supplies the original fixed-address regions, overlay loading, game heap, thread switching and required SDK behavior.

### Pointers and program loading

The game embeds 32-bit pointers in its structs and disc records. Widening them on x86-64 would break task layouts, array strides and disc data. The native build marks layout-sensitive pointer fields and allocates their targets inside a mapped 4 GB domain.

Overlays share space in Dreamcast RAM. The native build links them separately and resolves names shared with `1ST_READ.BIN`. Each time the game loads a program, the runtime restores its initial data and zeros its BSS. Game threads run on separate low stacks under the game's scheduler and task records.

### Starting the game

After [`make pc`](TESTING.md#pc-and-engine), run `build/engine/native/play` without arguments to start at the menus. The [runner](engine/native/runner.c) reads the extracted disc files and opens your VMU. It creates and formats a new card if the file is missing.

| Linux file | Default path | Override |
|---|---|---|
| [Settings](engine/native/settings.c) | `~/.config/sonic-adventure/settings.txt` | `--settings FILE` |
| [VMU](engine/native/card.c) | `~/.local/share/sonic-adventure/card.bin` | `--card FILE` |

`XDG_CONFIG_HOME` and `XDG_DATA_HOME` override the two base directories. `make play` supplies a disc path and a stage to start at Emerald Coast. That launch skips the default settings and VMU.

`play` looks up game statics by name in its own symbol table, so `make pc` leaves it unstripped. If the table or a required symbol is missing, `play` reports what it needs and exits.

## PC rendering

[`engine/pc/`](engine/pc) provides a Vulkan raster renderer with SDL3 for windowing, pads and sound (building headless when SDL3 is absent). Headless and windowed modes share the same picture pipeline; the window presents the latest completed picture at the display refresh rate without altering game timing, and pictures may render above 640 by 480 before filtering down.

SA1's adapter translates game geometry into engine resources independent of disc formats and Vulkan. The backend reads PVR textures, meshes, materials, palettes, fog and draw records without reading task records or running stage logic.

### The game adapter

[`engine/sa1/`](engine/sa1) gives the native game its drawing interface, recording each draw's mesh, transform, materials, shade, view and game-defined instance identity while keeping play-affecting visibility checks in game code:

- Basic models use SA1 palettes indexed by vertex normal against the light.
- Easy and simple models use their own lighting formulas.
- The full Ninja drawer uses its light queue and materials.
- Sprites preserve facing, scale, depth and texture frame.
- Screen polygons and lines preserve widths, blending and screen coordinates.
- Procedural geometry carries the bytes produced at the call.

Models rejected by the game's view test are still recorded with `SA_DRAW_OUT` so the renderer knows their state while faithful rendering omits them. Shared drawing rules and constants live in [`rules.h`](engine/sa1/rules.h) and are verified against copies by [`test_rules.py`](tests/test_rules.py).

### Transparency

In autosort mode, PowerVR sorts translucent fragments per pixel. The [PC shader](engine/pc/shaders/resolve.comp) sorts each pixel’s fragments and blends the nearest 64. `sa_pc_stats` counts fragments beyond that limit separately from fragments lost when the per-picture lists fill.

### The render-owned scene

The faithful renderer draws directly from each picture's records. With `sa_pc_options.rate` set, the backend also maintains a scene across pictures: each kept instance tracks its identity, current and previous transforms, mesh, materials, shade and resource lifetimes, and the game supplies act land via `sa_scene_begin` / `sa_scene_part` (including distant land omitted from the draw list).

Scene parts live until the act ends or a dependent resource is released. Pictures containing multiple game views place each draw in its recorded view; the scene retains act lights while each picture takes its shading from its own draws.

### Pictures between game frames

With a target display rate set, the PC draws extra pictures between game frames. It interpolates paired instance transforms, procedural geometry and views. Texture frames, HUD text, discrete colors and visibility come from the nearer game picture. Each picture supplies its own shading palettes. Without a target rate, the PC draws the game pictures unchanged.

If a scene store fills, the renderer draws the whole game picture and starts a fresh scene on the next one. If an intermediate picture overflows, the renderer shows the upcoming game picture for the rest of that interval. `sa_pc_stats` reports the filled store and fallback count.

## Sound and services

### Sound

The game queues sound in [`src/sound/`](src/sound). SA1’s adapter implements the game’s Shinobi and CRI calls. [`sound.cpp`](engine/pc/sound.cpp) handles the commands that Sega’s ARM7 driver, `MASARU.DRV`, receives on Dreamcast. It implements AICA sample formats, instrument banks, note envelopes, channel levels and panning, the game’s DSP program and ADX streams. The envelopes follow MAME’s implementation, credited in the source.

The game times sound cues by its own clock and stream state. Headless runs can write WAV output on game vsyncs. Windowed audio runs on its own thread. The command queue reports when it’s full.

### Input

PC input maps SDL3 keyboard and gamepad inputs onto port 0 (buttons, analog triggers and sticks, with configurable remapping, dead zones and rumble). The runtime updates pad state only when the game requests a sample.

### Saves

[VMU operations](engine/native/card.c) finish before control returns to the game. The runtime writes a temporary file beside the save, then atomically renames it into place. Until that rename succeeds, the previous save stays intact. The game keeps its original save formats and checksums.
