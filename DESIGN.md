# PulseShift — Game design and architecture

## Concept
A one-button, beat-grid auto-runner with three original neon stages. The player runs automatically and jumps over hazards, lands on solid tiles, and uses spring pads. The core loop is select → attempt → learn the rhythm → retry → clear. There is no score farming, network access, or monetization. All three built-in levels are selectable from the outset. Progress is recorded as best percent and clear flags.

## Visual design
480×272 native canvas, dark navy, cyan/violet/pink level palettes, geometric skyline, beat pulses, high contrast readable bitmap labels, simple rotating cube and death particles. Geometry is generated in code and batched into one GU triangle draw per frame. Two 512×272 RGBA8888 framebuffers consume 1,114,112 bytes of VRAM. No depth buffer or textures are needed. The command list uses 1 MiB main RAM; music is held in static main RAM (about 1.01 MiB reserved). Per-frame geometry uses a capped 24,000-vertex arena. Target: vblank-synchronized 60 Hz presentation on PSP 3000.

## Rhythm and physics
Each beat is 96 world pixels, each editor cell a quarter beat (24 px). The 60 Hz fixed simulation advances by BPM-dependent distance; a 44.1 kHz PCM sample clock maps to 735 sample frames per simulation step. Audio is output on a separate thread in 512-frame blocks, with queue depth used to estimate playback position. The soundtrack seeks to the checkpoint or restart sample. An explicit offset in settings adjusts simulation timing relative to audio. If sound is unavailable the simulation uses a monotonic timer. A long frame gap pauses play instead of simulating hundreds of missing steps. PSP audio latency and actual timing must be checked on the console.

## Levels
- Neon Awakening: 32 beats, 120 BPM. Single spikes, doubles, basic block landings.
- Circuit Breaker: 40 beats, 140 BPM. Doubles and alternating block patterns.
- Hyperdrive: 48 beats, 150 BPM. Spring pads, longer spike sets, block/spike transitions.
- Custom level: 16–96 beats; 8 vertical rows; spike, block, pad, erase; one locally saved slot. First four columns are reserved for a safe spawn. Pads are restricted to the ground. Test directly from editor; custom levels are not automatically certified solvable.

## State machine
Main menu → level select → play → pause or clear; death retries automatically. Practice stores up to 24 exact grounded runner snapshots and seeks music when restoring. Automatic checkpoints attempt to place every 240 ticks (4 seconds), waiting for a safe grounded state. Manual checkpoint and removal controls are available. Editor → options (track, length, save, return, menu) or playtest → pause/clear → editor. Settings store volume, timing calibration, debug display. Exit confirmation returns to XMB.

## Architecture
- `core.c`: portable level data, fixed-step physics, collisions, progress and level file validation.
- `gfx.c`: GU initialization, two framebuffers, capped vertex batching, procedural graphics, font rendering.
- `audio.c`: PCM buffers, audio thread, sample clock, sound effects, timer-fallback signaling.
- `main.c`: PSP input, state machine, checkpoints, editor, menus, profiling overlay, exit and session flow.
- `tools/generate_assets.py`: reproducible original music and XMB artwork; generated assets already included.
- `tests/test_core.c`: host-side solver and regression tests; no PSP API dependence.

## Deliberate scope decisions
Single player, cube-only physics, three short handcrafted stages, one editable slot, three looping 8-beat tracks, no custom song import or online sharing. More movement modes, multiple editor slots and longer songs are useful future additions, not requirements for this release. No firmware changes required. Real PSP compatibility and 60 FPS are targets, not verified claims.
