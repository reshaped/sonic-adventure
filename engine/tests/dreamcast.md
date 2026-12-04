# Dreamcast checks

These checks used a disc built with SH-4 GCC 16.2.0 and commit `810f9b4f` from a SH4ZAM fork. That revision is SH4ZAM `3ef3764` with the register-pinned FSCA outputs from upstream pull request 94. These checks cover only the fork revision. The tree fetches a [different SH4ZAM revision](../../PORTS.md#sh4zam-and-the-runtime). The disc ran in an emulator with its HLE BIOS. [dreamcast.py](dreamcast.py) builds the mesh and readout test ELFs.

## Speed Highway

Sonic's attract recording supplied the input. The game ran in 4:3 with 60 fps enabled. Each run covered 400 game frames between recording samples 400 and 1199. A timer around the readout draw calls measured their total cost per game frame. Busy time came from the game's frame timer. Both timers use the emulated SH-4 clock.

| Page | Mean draw time | Mean busy time | 95th percentile busy time |
| --- | ---: | ---: | ---: |
| OFF | 0.7 µs | 13.893 ms | 16.497 ms |
| FPS | 8.4 µs | 13.897 ms | 16.500 ms |
| PERF | 182.9 µs | 13.985 ms | 16.585 ms |

All three runs showed [both pictures](../../ENGINE.md#60-fps) on 399 frames and dropped the second on one.

The lighting-cache probe shrank from 1,744 to 284 bytes and the weld tree search from 92 to 80. For one run, only the two older function bodies were substituted at their linked addresses, with their four address relocations resolved. Busy time on the same recording averaged 13.923 ms with a 16.552 ms 95th percentile. The paired run with the newer functions averaged 13.893 ms with a 16.495 ms 95th percentile. Each run dropped the second picture on one frame.

## Playback

On the test disc, only the stick code used SH4ZAM's seven-term arctangent. At each active pad position, a stick test ELF compared the headings from SH4ZAM and the runtime. The largest heading difference was one angle unit (1/65,536 of a turn). Of 64,911 active stick positions, 148 changed heading. The six shipped recordings contained 11,845 active samples. One Amy sample and two Big samples changed heading. Five demos reached their end markers. Knuckles restarted after 1,046, 654 and 654 samples on both the test disc and the original disc. The tree's port uses SH4ZAM for every call to the runtime's `atan2f`, `atan2`, `asinf` or `acosf`. So its play floats may differ from the console's in many more places than the stick's, and a demo's replay may drift. [`test_sh4.py`](../../tests/test_sh4.py) compares the port's arctangents with the original disc's.

## Geometry

A nonuniformly scaled translucent strip crossed the screen edge and near plane with MODEL_CLIP clear. Each case emitted geometry. With MODEL_CLIP set, the original sphere test culled the fixture. An ordinary model drawn before and after the test emitted identical defined header and vertex words.

## Twinkle Park

Twinkle Park's kart ran through boarding, driving, rails and release in both modes. The harness positioned it for boarding and rail entry, then induced a wreck. These checks don't compare the rider and smoke frame by frame.
