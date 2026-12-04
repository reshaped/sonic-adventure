# Engine

The Dreamcast and PC ports run *Sonic Adventure*'s C game code. `make` reconstructs SEGA's binaries byte for byte; `make dc` builds the Dreamcast port with GCC, and `make pc` builds the native PC game. A PSP backend and Windows build are planned.

The game keeps its tasks, collision, camera, animation and rules. The engine supplies input, storage, sound, resources and rendering: all five on PC, and rendering on Dreamcast, where the game keeps the Katana SDK for the rest.

[PORTS.md](PORTS.md) documents the non-matching code and the Dreamcast port's compiler and link; [TOOLCHAIN.md](TOOLCHAIN.md) documents the matching reconstruction.

- **Architecture:** [Source boundaries](#source-boundaries), [C ABI](#c-abi), [Memory and lifetimes](#memory-and-lifetimes).
- **Game behavior:** [Numbers](#numbers), [Visibility](#visibility).
- **Platforms:** [Dreamcast](#dreamcast), [Native game](#native-game), [PC rendering](#pc-rendering), [Sound and services](#sound-and-services).
- **Building:** [Build goals](#build-goals).

## Source boundaries

| Part | Responsibility | Source |
|---|---|---|
| Game | Tasks, collision, animation, camera, drawing decisions and game state | `src/`, `sdk/`, `modules/`, `events/` |
| Game adapter | Translates SA1's calls and data into engine records | `engine/sa1/` |
| Core | C ABI, arenas, handles and events | `engine/include/`, `engine/runtime/` |
| Play math | SH-4 arithmetic that game behavior reads | `engine/numeric/` |
| Dreamcast | PowerVR submission, rendering, presentation and frame pacing | `engine/dc/` |
| PC | Vulkan rendering, SDL3, input, sound and storage | `engine/pc/` |
| Native runner | Compiles the game's C for a host and loads its programs | `engine/native/`, `engine/tools/` |

The game reaches the engine through [`sa_engine.h`](engine/include/sa_engine.h) and SA1's [`sa_sa1.h`](engine/sa1/sa_sa1.h). On Dreamcast it also uses the headers and model walk under [`engine/dc/`](engine/dc). Where [`config/dreamcast.mk`](config/dreamcast.mk) replaces a source, calls keep the game's, Ninja's or Kamui's names. Backends provide services; they don't call the game's scheduler or read its task memory.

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

Calls that can fail return `sa_result`. `SA_OK` means success, nonnegative values describe other outcomes and negative values report errors.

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

A handle is 32 bits, packing its kind, slot and generation. Releasing a handle invalidates it immediately; reusing the slot advances its generation, wrapping after 255 reuses.

The ABI takes no callbacks from the game. The game polls events and runs its own scheduler. One thread calls an engine.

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

**PC play math.** On PC, play math targets identical bits on every host because [`recorder.c`](src/progress/recorder.c) replays pad recordings over pad 0, where a single differing float can desynchronize a demo. Math used only for rendering may use native host arithmetic.

A host uses [`play_math.h`](engine/numeric/play_math.h) wherever host arithmetic would produce different bits: `FTRV`, `FIPR`, `FSCA`, `FSRRA`, `FMAC`, conversions, comparisons and scalar operations under the game's rounding mode. The library depends on neither the engine nor the game and gives identical bits regardless of host FPU state. [`math.c`](engine/numeric/math.c) is the readable reference; [`fast.c`](engine/numeric/fast.c) matches it with integer arithmetic, tables and bounded approximations and is what the native game links. Built with `SA_NUMERIC_CONSOLE`, both match the console's rules for denormal operands, NaN payloads, `FIPR`, `FTRV`, `FSCA` and `FSRRA`; `make pc` links the default build.

**Dreamcast port math.** The Dreamcast port does not aim to match the retail game's floating-point bits, so demo playback can drift (the matching build and port content keep exact disc bytes). Both play and rendering compile with `-ffast-math -ffp-contract=fast -mno-ieee` ([Floats](PORTS.md#floats)) and use SH4ZAM routines—including approximations—where their accuracy and preconditions fit the call site.

- GCC parses constants to nearest, may fold or fuse arithmetic, and compiles `<=` / `>=` via `FCMP/GT` so NaN compares true just as in SHC's output.
- Because `-ffast-math` implies `-ffinite-math-only` and `-fno-signed-zeros`, tests for NaN, infinity or `-0.0F` inspect IEEE-754 bit patterns through [`float_bits.h`](sdk/include/float_bits.h).
- Where a difference of equal products must stay exact zero, [`unfused.c`](engine/dc/unfused.c) compiles outside LTO with `-fno-fast-math -ffp-contract=off` and Ninja uses `shz_opaquef`.
- Play math must preserve signs, axes, units and ranges; reject an approximation if a player could see or feel a missed collision, jittering camera or stuck object. The runtime's `atan2f`, `asinf` and `acosf` use SH4ZAM, so headings can differ by a fraction of a Ninja angle unit ([SH4ZAM and the runtime](PORTS.md#sh4zam-and-the-runtime)). Any change adopting an approximation must state its error bound and what reads the value.

## Visibility

The engine separates two kinds of visibility:

- **Compatibility visibility** is a decision game logic reads. It stays in game code under play math—a dash panel, for example, advances its animation only when the game's view test sees it, so a renderer cannot alter that test without altering play.
- **Presentation visibility** decides what a backend draws. A backend may cull extra geometry, render another view or keep offscreen objects, but never advances tasks, consumes random numbers or alters play.

## Dreamcast

`make dc` builds the port with GCC 16.2, replacing selected assembly and SDK routines while keeping the game's C and guarded non-matching code. [PORTS.md](PORTS.md) gives the compiler, flags and link rules; [`config/dreamcast.mk`](config/dreamcast.mk) lists the replacements and added sources.

The Dreamcast backend uses SH4ZAM where its SH-4 math routines fit. [`batch.h`](engine/dc/batch.h) supplies batched projection, dot products, lighting and store-queue output that SH4ZAM's single-vector routines don't cover. Ninja and Kamui remain where the game needs their state and services.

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

Kamui owns the frame in the retail image. [`owner.c`](engine/dc/owner.c) replaces `kmRender`, `kmFlipFrameBuffer` and `kmResetPointer` (including their interrupt handling) while keeping Kamui's texture management, DMA, vertex buffers and register helpers. It refuses `kmRenderDirect` and the two render-to-texture calls, which the game never reaches, while preserving visible statistics and callback order.

The opaque list streams directly to the tile accelerator as the game writes it; buffered lists submit in the game's order at the end of the picture.

### 16:9

16:9 widens the horizontal view by one-third while still drawing into 640 by 480 pixels, which a 16:9 display stretches back to shape. Ninja's projection aspect stays unchanged; the game's view-test window widens during play but stays 4:3 in attract demos and recordings ([16:9](README.md#169)). 2D draws keep their pivot at the center or an edge so full-screen covers still cover. [`wide.c`](engine/dc/wide.c) sets the aspect and draws side bands when the window stays 4:3; the PC uses the same rules through SA1's adapter.

### 60 fps

A split frame produces two pictures for one game frame without doubling simulation steps. The first picture takes step 0's draws; the second takes step 1's and replays needed draws from step 0.

**Keeping simulation state intact.** Because the shipped game has no second draw pass, the extra pass must leave everything a game step reads unchanged ([`port.h`](src/system/port.h)). It preserves `rand()` state and, after running draw callbacks, restores each object's work record, each player's motion, record and shapes, and any extra bytes the object registered. SEGA calls that register collisions, spawn particles or play sounds are suppressed during the pass; callbacks writing any other game-read state restore it themselves.

HUD counters (rings, lives and time) draw after the steps. The second picture shows their end-of-frame values, and the next frame's first picture normally shows their post-step-0 values so hundredths advance on every picture. If a frame fills every object-marking slot, the next frame's first picture shows the previous frame's final HUD values instead.

**Objects that draw before moving.** An object that draws before advancing would otherwise show the same pose in both pictures. For the second picture, the presenter rewinds it to the rotation, position and scale from the start of its last step—and also rewinds its tick, timer and work variables if the object doesn't modify them before drawing.

- **Extra registered bytes:** Object kinds can register additional draw-read bytes, as done for the floating item box, Kiki, Hot Shelter's crane, Final Egg's discharge lamp, Sky Deck's shell launcher, Casinopolis's lion, Speed Highway's police cars, Station Square's cars, Hedgehog Hammer's machine (targets, time and score), and four land texture scrollers/cyclers (Mystic Ruins scroll and cycles, the Past scroll, and Emerald Coast act 1 waves).
- **Objects without a draw callback:** The presenter cannot replay these automatically, so many draw themselves on step 1—including Sky Deck's aircraft, Red Mountain's flame skulls, Chaos 4, the leon, broken enemy pieces, explosion sparks, and player/boss attack effects. Unmodified callback-less objects (such as Chaos's ribbon beads) and unregistered private records (such as a Casinopolis pirate's tumble) remain at 30 fps.

**Once-per-frame logic and halfway interpolation.** Logic that SEGA runs once per frame—and animations that advance inside step-0-only draws—only change once per frame, so step 1 sees the same state the frame leaves behind. Because the second picture displays one vsync after the first, participating draws interpolate floats and angles halfway across that change (or half a step ahead if the first picture already showed the change) without keeping the interpolated values, falling back to the uninterpolated end-of-frame state on jumps or resets.

- **Interpolated objects:** Freed animals, Station Square / Mystic Ruins / Past walkers, dash panels, spinners, Kiki's action blends, hint boxes, Chaos 4's swamp and reeds, Windy Valley's rotors and wind-path leaves, Twinkle Park's flags, Red Mountain's gears and machines, Sky Deck's machines, Speed Highway's car wheels, Emerald Coast's fish school, Casinopolis's flies and Hot Shelter's jellyfish.
- **Swarm storage:** The fish school, flies and jellyfish record each member's first-picture position and facing in bounded stores outside the game's heap; any swarm exceeding store capacity draws uninterpolated.
- **Uninterpolated 30 fps animations:** Objects that don't interpolate still update once per frame (for example Chaos 4's water texture, the leon's tail, pushable boxes and Casinopolis's fan bits).

**Capacity limits and fallback.** The presenter holds a fixed number of redrawn objects per frame (shown as `REWINDS` in the `PEAK` readout when it is the act's fullest store). Objects beyond that cap, objects with children, and objects whose mode changes mid-frame draw at their end-of-frame state (or self-interpolate from it, as hint boxes do). Checkpoints and Final Egg's conveyor belts have children, so their own callbacks draw their spinning lamps and belts from the last step's state.

If the camera stays still on step 0 after moving only on later steps of the previous frame, objects that normally self-draw on step 1 skip that draw and fall back to their draw callback or recorded step-0 draws (or draw nothing if none were recorded). Splitting engages only after enough consecutive frames finish with time to spare, and drops back to one picture whenever the frame, upload queue or fixed draw storage cannot fit two.

### The readout

[`overlay.c`](engine/dc/overlay.c) renders the readout: FPS, frame times, SH-4 cache counters, per-task times (`TASKS`) and the 16:9 / 60 fps toggles ([The readout](README.md#the-readout)). Hooks in [`task.c`](src/system/task.c) collect per-task timings only while the `TASKS` page is open (zero timer reads or hash probes when closed).

On boot, [`sh4zam_splash.c`](engine/dc/sh4zam_splash.c) shows the SH4ZAM splash screen (skippable with Start) after the Sega logo by unpacking a PRS-compressed indexed bitmap into a `syMalloc` buffer and freeing it before the logo sequence resumes.

### Crash screen

[`crash.c`](engine/dc/crash.c) writes 3 by 5 glyphs directly into the displayed frame buffer one video-memory word at a time, allowing exception, interrupt and vblank handlers to draw reports without calling the renderer.

**Report contents.** Every report shows the cause, `PC`, `SR`, `SP`, game mode, stage, act, and candidate return addresses scanned from the stack (not unwound, so stale return addresses may appear). Crash and `port_stop` reports add `VBLANK PC` (the last PC interrupted by vblank) above the caller list. Crash reports also add the cause name (e.g. `ADDRESS ERROR ON A READ` or `IRL INTERRUPT AT LEVEL 4`), `PR`, `R0`–`R14`, and cause-specific details on the `SP` line: fault address for address/TLB faults, `FPSCR` for FPU faults, trap number for `TRAPA`, or system-bus normal/external/error status for IRL interrupts. Hang reports include `PR` when captured from Shinobi's outer interrupt frame.

**Exception and interrupt takeover.** `syIntInit` installs `syIntBrkRteRte` for every exception and interrupt code from `0x40` to `0x800`; that default handler restores saved registers, sets `SR.BL`, and jumps to `H'AC000010` ([`syIntIsr.src`](sdk/shinobi/syIntIsr.src)). With `SR.BL` set, no hang watch can fire while the sound CPU keeps playing.

`sbInitSystem` calls `crash_install`, which places a trampoline over each of Shinobi's three VBR stubs (general exceptions, TLB misses and interrupts):

- **Unhandled events (handler is still `syIntBrkRteRte`):** The crash screen takes the event, enables the FPU with the game's `FPSCR`, switches to its own stack, draws the report and halts. This catches address errors, illegal instructions (in or out of delay slots), `TRAPA`, FPU and FPU-disabled exceptions, user breaks, TLB exceptions (the MMU stays off), and unhandled interrupts—so the port may halt where a retail console wouldn't.
- **Handled events:** Forwarded to Shinobi's original stub after 25 extra instructions, preserving all entry registers except `DBR` (which holds entry `R0`, unused on this path) and `SR.T` (saved in `SSR`, unread by the stub). Kamui's level-6 vblank chain and Shinobi's level-4 bus handler (GD drive, Maple, G2 DMA) keep running normally.
- [`test_crash.py`](tests/test_crash.py) runs the trampolines and entries in an SH-4 model for every event code at every vector and checks all cause names.

**Explicit stops (`port_stop`).** On Dreamcast, `port_stop` draws the report and halts when a required game program or stage/character/demo data file fails to open, size or read (`loader_failed`; see [`loader.h`](src/system/loader.h) and [`must_load.h`](src/system/must_load.h)), including sector read errors after opening. An open lid or changed disc still returns to the boot ROM—except when `gdFsStopRd` cannot cancel an active read, because the drive still owns the destination buffer. On PC, `port_stop` prints the failure and exits with status 2 ([`runner.c`](engine/native/runner.c)).

**Hang watches.** Two watches detect stalls without halting the game (so a report can appear over a slow load that later recovers):

| Watch | Mechanism | Behavior |
|---|---|---|
| **Vblank watch** | Joins the vblank chain after the first frame ends; counts vblanks without a frame end or flip request | Draws at 1,800 vblanks (30 s at 60 Hz) and redraws every 30 vblanks. Reads `PR` and `R0`–`R14` from Shinobi's pushed vblank frame, lists the last four distinct interrupted PCs on `SEEN` (newest first), and prints `IN A HANDLER OVER <PC>` if vblank preempted another interrupt handler (such as a level-4 handler after lowering its mask) |
| **TMU2 stall watchdog** | Priority-15 1 Hz timer interrupt (`stall_tick`) armed on the first observed vblank; TMU1 belongs to [`timer.c`](src/system/timer.c), and `sbExitSystem` disarms TMU2 via `crash_stop` | Fires after 10 seconds without a vblank, even when interrupts are masked at levels 1 through 14 (including inside Kamui's level-6 vblank handler or Shinobi's level-4 bus handlers), catching masked hangs that vblank alone cannot see |

Neither watch can fire when interrupts cannot reach vblank or TMU2:

- a loop running with `SR.BL` set or interrupt mask level 15;
- an exception taken with `SR.BL` set (inside Shinobi's stubs/masters or the crash screen's entry), which triggers a manual reset into the boot ROM.

Once armed, the watches catch loops waiting on the sound CPU or other hardware whenever `SR.BL` is clear and `SR.IMASK < 15`. Because the sound CPU runs independently, streamed audio can keep looping during any SH-4 stall; a frozen picture with repeating sound and no report cannot by itself distinguish `SR.BL`, mask level 15, or a manual reset—only console hardware can tell which occurred.

## Native game

`make pc` builds the game natively for a host from the original disc. It compiles the same non-matching C as the Dreamcast port, omitting SH-4-specific code and Dreamcast draw submissions ([Switches](PORTS.md#switches)). Clang compiles the game's C to typed LLVM IR for the native build's adaptation passes:

| Tool | Responsibility |
|---|---|
| [`marks.py`](engine/tools/marks.py) | Keeps 32-bit pointers in records whose layout the game depends on |
| [`refs.py`](engine/tools/refs.py) | Lowers marked pointer operations that the host backend can't select directly |
| [`tools/floats.py`](tools/floats.py) | Reproduces SHC's constants and floating-point expressions |
| [`asm2c.py`](engine/tools/asm2c.py) | Translates selected shipped SH-4 assembly to C over a register model and play math |

The native slice also supplies the original fixed-address regions, overlay loading, game heap, thread switching and required SDK behavior.

### Pointers and program loading

The game embeds 32-bit pointers in its structs and disc records; widening them on x86-64 would break task layouts, array strides and disc data. The native build marks layout-sensitive pointer fields and allocates their targets inside a mapped 4 GB domain.

Because overlays overlap in Dreamcast RAM, the native build links them separately, resolves names shared with `1ST_READ.BIN`, and restores initial data and zeroed bss whenever the game loads a program file. Game threads run on separate low stacks under the game's scheduler and task records.

### Starting the game

A run loads directly from the disc and uses local files for player settings and a VMU image (configurable on the command line; created and formatted automatically if missing), preserving original menus, save formats, progress and Chao data.

`play` looks up certain game statics by name in its own symbol table, so `make pc` leaves it unstripped; a stripped binary or one missing a required symbol refuses to start and reports what's missing.

## PC rendering

[`engine/pc/`](engine/pc) provides a Vulkan raster renderer with SDL3 for windowing, pads and sound (building headless when SDL3 is absent). Headless and windowed modes share the same picture pipeline; the window presents the latest completed picture at the display refresh rate without altering game timing, and pictures may render above 640 by 480 before filtering down. On a device with ray queries it can [ray trace](#ray-tracing) each picture instead.

SA1's adapter translates game geometry into engine resources independent of disc formats and Vulkan. The backend reads PVR textures, meshes, materials, palettes, fog and draw records without reading task records or running stage logic.

### The game adapter

[`engine/sa1/`](engine/sa1) gives the native game its drawing interface, recording each draw's mesh, transform, materials, shade, view and game-defined instance identity while keeping play-affecting visibility checks in game code:

- Basic models use SA1 palettes indexed by vertex normal against the light.
- Easy and simple models use their own lighting formulas.
- The full Ninja drawer uses its light queue and materials.
- Sprites preserve facing, scale, depth and texture frame.
- Screen polygons and lines preserve widths, blending and screen coordinates.
- Procedural geometry carries the bytes produced at the call.

Models rejected by the game's view test are still recorded with `SA_DRAW_OUT` so the renderer knows their state while faithful rendering omits them. A draw may also carry a hint where the game's own data distinguishes it: the stage's backdrop (`SA_DRAW_BACKDROP`), the game's stand-in shadow (`SA_DRAW_SHADOW`) or a liquid's surface (`SA_DRAW_LIQUID`); [`sa_sa1.h`](engine/sa1/sa_sa1.h) gives the rule behind each. Shared drawing rules and constants live in [`rules.h`](engine/sa1/rules.h) and are verified against copies by [`test_rules.py`](tests/test_rules.py).

### Transparency

PowerVR sorts translucent fragments per pixel rather than by whole draw or triangle. The PC backend mirrors this by sorting each pixel's fragments and composing the nearest 64; `sa_pc_stats` counts fragments dropped past 64 separately from fragments lost when per-picture lists fill.

### The render-owned scene

The faithful renderer draws directly from each picture's records. With `sa_pc_options.rate` set, the backend also maintains a scene across pictures: each kept instance tracks its identity, current and previous transforms, mesh, materials, shade and resource lifetimes, and the game supplies act land via `sa_scene_begin` / `sa_scene_part` (including distant land omitted from the draw list).

Scene parts live until the act ends or a dependent resource is released. Pictures containing multiple game views place each draw in its recorded view; the scene retains act lights while each picture takes its shading from its own draws.

### Pictures between game frames

With a target display rate set, the PC interpolates intermediate pictures between game frames—blending paired instance transforms, procedural geometry and views while taking non-interpolable attributes (texture frames, HUD text, discrete colors and visibility) from the nearer game picture and shading from each game picture's palettes. Without a target rate, game pictures render unchanged.

The scene retains a game picture whole or not at all. If a scene store fills, the full game picture draws in place of interpolated pictures and the next picture restarts cleanly (as after a cut); if an interpolated picture overflows, the upcoming game picture replaces it for the rest of that interval. `sa_pc_stats` reports the filled store and fallback count.

### Ray tracing

With `sa_pc_options.rays` set, the backend ray traces each picture's meshes instead of rasterizing them with the game's vertex lighting. It needs a Vulkan 1.2 device with ray queries and acceleration structures, among other features; without them it rasterizes and says so at startup. `rays` sets the lighting sample budget per traced pixel. `sa_pc_rays` changes it between pictures, and in a window F10 switches ray tracing off and on, which the title shows. `sa_pc_options.render_scale` scales the width and height of the traced picture from 0.5 to 1. At two-thirds scale, the mesh pass traces about four ninths as many pixels as at full scale.

On its first draw, a mesh on the traced path gets a bottom-level acceleration structure. Each traced picture builds a top-level structure over the instances. Those include models the game's view test rejected (`SA_DRAW_OUT`) and scene parts the game left out of its draw list: camera rays ignore them, but shadow, bounce and reflection rays can still hit them. Turning the camera doesn't by itself remove those meshes from the lighting calculation. Single-sided materials (`SA_MAT_CULL`) cull back faces on camera and reflection rays—in hardware when an instance's materials are uniformly single-sided, and per triangle when mixed—while shadow and bounce rays stay double-sided so thin walls can block them from either side. Sprites, effect triangles and screen draws stay rasterized over the traced picture, with depth-tested draws testing against the traced depth. [Pictures between](#pictures-between-game-frames) are traced too, with the nearer game picture's meshes at interpolated transforms.

Lighting is hybrid: the game's shading is the base, and rays decide how much of it a surface receives. The game shades a point from a palette, indexed by the angle between the point's normal and the draw's light, or under Ninja's full drawer (`SA_SHADE_LIGHTS`) from ambient, directional and point lights. For palette shading, the entry for a normal perpendicular to the light supplies the ambient part, and the excess of the light-facing entry over the ambient entry supplies the sun's part. Under `SA_SHADE_LIGHTS`, Ninja's ambient term supplies the ambient part and its primary directional light supplies the sun's part.

- A jittered area-light shadow ray toward the sun's disc scales the sun's part and records the distance to the nearest occluder, so shadows stay crisp near contact and soften smoothly over distance.
- A bounce ray scales the ambient part by nearby occlusion, gathers sunlit color bleed, secondary ambient bounce, emissive glow and sky-dome fill, and records the nearest occluder distance for contact-hardening ambient occlusion.
- Where sunlight is missing, a stochastic ray in a cone around straight up against objects casts a soft contact shadow underneath characters and props. A draw counts as an object for this shadow if it isn't part of the act's scene and its farthest corner is less than 50 units from its center. That excludes large draws such as a cave drawn by a task. The game's blob shadows (`SA_DRAW_SHADOW`) are left out.
- A material flagged `SA_MAT_EMISSIVE` has a texture that shows a light source; SA1's client sets the flag from the texture names in [`engine/sa1/emissive.h`](engine/sa1/emissive.h). Its bright texels are shown unshaded, and its triangles are lamps: they light what is near them from where they are, cast shadows, and add specular glints on glossy and metallic surfaces. Additive sprites in the world and `SA_LIGHT_POINT` lights under `SA_SHADE_LIGHTS` are lamps too, as spheres. A lamp lights up to 50 units from its shape, since the palettes already hold a room's general lighting.
- A liquid's surface (`SA_DRAW_LIQUID`) reflects with a footprint-filtered multi-octave ripple normal, distance fog, elevation-indexed sky misses and a footprint-adaptive GGX sun path. An environment-mapped material (`SA_MAT_ENV`) reflects cleanly across smooth geometry with metallic Fresnel tinting and sun glints, fading back to its environment map on tightly curved surfaces. A backdrop (`SA_DRAW_BACKDROP`) is shown as the game drew it.

The stage's light is not a sun everywhere: indoors it shines through the roof. A world-snapped `5×3×5` grid of enclosure probes around the camera measures how much nearby geometry the sun reaches. The probes are 120 units apart. Their readings are smoothed across grid shifts; probes buried inside geometry or suspended below terrain are discarded. Each surface point trilinearly samples the grid biased slightly along its face normal, falling back to a camera probe at the edges, so sunlit exteriors seen through doorways or cave mouths keep sun shadows while interiors keep the game's lighting without switching the whole picture between indoor and outdoor lighting.

One camera ray finds the surface at each traced pixel. The lighting rays sample ambient occlusion, indirect bounce, lamp light, soft sun visibility and overhead object shadows. With `rays` below 64, the lighting estimates are denoised: accumulated over time by reprojection with a 3×3 same-surface firefly clamp and variance tracking, then jointly filtered across each surface using full-precision depth, tangent-plane distance and normal weights. Occlusion and shadow filter radii scale with nearest-blocker distance so contact shadows stay sharp while distant penumbras soften cleanly. At 64 rays and above, the lighting denoiser is skipped. Translucent surfaces are blended along the camera ray.

A traced picture is then antialiased over time. Each picture's camera rays cross their pixels at a new point of a Halton sequence; motion vectors are dilated across the 3×3 closest-depth neighborhood so moving silhouettes stay crisp, and temporal history is Catmull-Rom resampled and YCoCg variance-clipped. Under a render scale the same pass reconstructs the display resolution, and textures sample at the display-resolution mip level. A light Contrast-Adaptive Sharpening pass runs on the final display output. Its result never feeds back into temporal history.

The model has limits:

- A sky, a blob shadow or a liquid without its [hint](engine/sa1/sa_sa1.h) is traced as an ordinary surface.
- A model the game's code writes for a single draw is rasterized with the game's lighting, and casts no shadow.
- A traced translucent surface writes no depth, so a rasterized sprite behind it draws over it.
- In a picture between, a model that changes shape steps at the midpoint.

## Sound and services

### Sound

Game sound queues stay in [`src/sound/`](src/sound). SA1's adapter implements the game's Shinobi and CRI calls, and [`sound.cpp`](engine/pc/sound.cpp) handles the commands that SEGA's ARM7 `MASARU.DRV` receives on Dreamcast: AICA sample formats, instrument banks, note envelopes (following MAME's implementation, with license notice), channel levels/panning, the game's DSP program and ADX streams.

Sound-dependent game logic uses the game's clock and stream state rather than SDL audio timing. Headless runs can emit WAV output on game vsyncs; windowed audio renders on its own thread. The command queue is fixed-size and reports overflow rather than dropping commands.

### Input

PC input maps SDL3 keyboard and gamepad inputs onto port 0 (buttons, analog triggers and sticks, with configurable remapping, dead zones and rumble). The runtime updates pad state only when the game requests a sample.

### Saves

PC VMU data lives in local files; storage calls complete synchronously from the game's perspective. Writes go to a temporary file beside the save and atomically rename into place so interruptions leave the previous save intact, keeping original save formats and checksums.

## Build goals

[`engine/engine.mk`](engine/engine.mk) and [`engine/mk/`](engine/mk) define the engine goals; matching and Dreamcast goals (`make`, `make check`, `make dc`, `make dc-disc`, `make dc-check`) don't include them.

| Command | What it does |
|---|---|
| `make` | The retail matching reconstruction |
| `make dc` | The GCC Dreamcast port |
| `make dc-disc` | A disc image of the Dreamcast port |
| `make pc` | The native game, `play`, from the disc |
| `make play` | The native game in a window, from Emerald Coast's start |
| `make native` | A headless run of the native game for a fixed count of frames |
| `make engine-test` | The ABI, runtime, numeric and backend tests |
| `make accept` | Every gate that a change must pass, recorded in `build/accept.txt` |
