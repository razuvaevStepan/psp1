# PULSE//SHIFT

Original native PSP rhythm platformer | v1.0.0 source release

Target: PSP 3000 / PSP 3006, firmware 6.61 PROmod custom firmware. Native C + PSPSDK, GU graphics, no desktop runtime or emulator required on console. 480×272, 60 FPS target. All artwork and music included; no Geometry Dash assets used.

**Build status:** the portable core is compiled and tested on Linux. PSPDEV, Docker, PPSSPP and physical PSP are unavailable in the authoring environment, so no EBOOT.PBP is included or claimed to have been built. The GitHub Actions workflow compiles and packages the native executable when run. See `TESTING.md` for exact checks and limitations.

## Features

Three original beat-grid levels, three electronic PCM soundtracks, jump/death/clear sound effects, normal and practice modes, automatic and manual checkpoints, controller-operated grid editor with save/load and playtest, progress and settings, timing calibration, procedural neon graphics and FPS overlay. See `DESIGN.md` for game design.

## Easiest build: GitHub Actions (Windows or any OS)

1. Extract the source archive on your computer.
2. Create a GitHub repository. Commit the **contents** of the PulseShift folder, including `.github/workflows/build.yml` (hidden folder). GitHub Desktop or git is easiest. You may use a private repository.
3. Open the repository on GitHub, click **Actions**, select **Build PSP homebrew**, then **Run workflow** if it has not started automatically. Ensure Actions are enabled in repository settings.
4. Open the completed successful run. Under **Artifacts**, download **PulseShift-PSP-install**. It contains the native EBOOT and music, organized in the PSP folder structure.
5. Extract this artifact to the root of your PSP Memory Stick. Do not copy the source archive to the PSP as an executable.

The workflow uses the official `pspdev/pspdev:latest` image, runs the host gameplay tests, builds the PRX/EBOOT with PSPSDK, verifies PBP header structure, and uploads the install tree. The image tag is rolling; exact compiler revisions can change. If it fails, inspect the build log and save the full error message.

## Local Linux / WSL2 build

Install the PSPDEV SDK following <https://pspdev.github.io/> or download an appropriate Linux prebuilt archive from <https://github.com/pspdev/pspdev/releases>. Extract the SDK so `psp-config` and `psp-gcc` exist inside `$PSPDEV/bin`. Example for an SDK extracted into `$HOME/pspdev`:

```sh
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:$PATH"
psp-config --pspsdk-path
psp-gcc --version
cd /path/to/PulseShift
make clean
make -j2
make package
python3 tools/check_pbp.py EBOOT.PBP
```

On Windows install WSL2 (Ubuntu), put project files inside your Linux home directory for fast builds, then run the same commands in the WSL shell. Install any host runtime dependencies required by your chosen PSPDEV distribution. Do not use a normal Windows or Linux compiler to produce EBOOT.PBP. The portable core alone can be tested using `sh tests/run.sh` with an ordinary C compiler.

Debug build: `make clean && make DEBUG=1 && make package` (lower performance expected). Release build: `make clean && make && make package`. `make package` creates `release/PSP/GAME/PulseShift/`.

## Docker build

Linux / WSL / macOS (Docker installed and running):

```sh
cd /path/to/PulseShift
docker pull pspdev/pspdev:latest
docker run --rm -v "$PWD:/source" -w /source pspdev/pspdev:latest sh -c 'make clean && make -j2 && make package'
```

Windows PowerShell (Docker Desktop, Linux containers):

```powershell
cd C:\path\to\PulseShift
docker run --rm -v "${PWD}:/source" -w /source pspdev/pspdev:latest sh -c 'make clean && make -j2 && make package'
```

## Installation after a successful native build

Copy the `PSP` folder from `release/` onto the root of your memory stick, merging with the existing PSP folder. Final layout:

```
ms0:/PSP/GAME/PulseShift/
    EBOOT.PBP
    assets/music/track0.pcm
    assets/music/track1.pcm
    assets/music/track2.pcm
```

Launch **Game → Memory Stick → PulseShift** from the XMB. Progress files `progress.dat` and `custom.lvl` are created beside the executable as needed. Backups have `.bak` suffixes. No plugins, firmware flashing, or system-file changes are required by the game.

## Controls

| Context | Button | Action |
|---|---|---|
| Menus | D-pad Up/Down | Navigate |
| Menus | Cross / Circle | Confirm / back |
| Gameplay | Cross or D-pad Up | Jump; hold to jump again on landing |
| Gameplay | Start | Pause / resume via menu |
| Gameplay | Select | Restart from beginning |
| Practice | Square | Set checkpoint when grounded and safe |
| Practice | Triangle | Remove latest checkpoint |
| Editor | D-pad | Move cursor (hold to repeat) |
| Editor | L / R | Cycle obstacle brush |
| Editor | Cross / Circle | Place / erase |
| Editor | Triangle | Save custom level |
| Editor | Start | Playtest; pause then Leave Level returns to editor |
| Editor | Select | Editor options: track, length, save, main menu |
| Options/settings | D-pad Left/Right | Adjust selected value |

Practice automatically restores the most recent checkpoint after death. Select restarts the entire level and clears checkpoints. Normal mode always restarts from the beginning. Practice and editor playtest never increase official progress. Unsaved editor changes remain in memory until exit; saving a modified custom level resets its old best score. Reducing the custom level length permanently erases cells beyond the new boundary. The first four columns are reserved for spawn; a pad can only be placed in row zero.

## Timing and performance

The game uses a fixed 60 Hz simulation. Native 44.1 kHz PCM audio is streamed from RAM to a dedicated PSP audio channel. Playback sample position is estimated from queued frames minus unplayed frames, and physics follows that clock. In Settings, a positive sync offset advances the gameplay relative to the music, a negative offset delays it (16.7 ms increments). If the audio channel or asset fails, timer mode permits gameplay without music. Vblank synchronizes double-buffered rendering. The debug overlay shows measured FPS, frame time, vertex count and simulation ticks. The 333 MHz clock is requested via PSP power API; no guarantee it is accepted or that 60 FPS is achieved on every system.

## Troubleshooting

- **800200D2 / 80020148 / corrupt icon**: verify you copied the actual CI-generated EBOOT rather than source or a truncated download. Confirm folder layout, CFW is active, and native build log succeeded. Build uses user-mode PRX packaging, firmware target 6.60 for 6.61 compatibility. Error codes have multiple potential causes; these checks are not a guaranteed fix.
- **Black screen or freeze**: test a clean build in PPSSPP and on PSP. Report exact firmware, whether XMB icon shows, and whether music begins. Temporarily remove other runtime plugins only if you know how to restore their original configuration. Do not flash firmware.
- **No music**: keep `assets/music/` next to EBOOT, verify sizes listed below and volume. TIMER MODE means sound playback was not available. Restart game after restoring files.
- **Save failure**: check free space and Memory Stick health. Copy backups before deleting files. Corrupt/missing data loads the backup if valid, otherwise default settings or an empty custom level.
- **Suspend/resume**: a long frame gap pauses the simulation, and resume restarts the audio clock at the current tick. Suspend recovery remains unverified on hardware.
- **Poor FPS**: use release build, enable debug overlay, capture frame time and FPS, and report which level/scene. Stable 60 FPS requires hardware testing.

## Original assets

PCM tracks (signed little-endian 16-bit mono at 44,100 Hz): `track0.pcm` 352800 bytes; `track1.pcm` 302400 bytes; `track2.pcm` 282240 bytes. All are 8-beat loops. No MP3 decoder or external assets required. Regenerate with `python3 tools/generate_assets.py` after installing NumPy and Pillow. The generated XMB artwork is already provided.

## References

- PSPDEV installation: https://pspdev.github.io/installation/docker.html
- Official PSPDEV project: https://github.com/pspdev/pspdev
- PSPSDK build configuration: https://github.com/pspdev/pspsdk/blob/master/src/base/build.mak
- SDK samples / GU initialization: https://pspdev.github.io/basic_programs.html
- PSP audio API: https://pspdev.github.io/pspsdk/pspaudio_8h.html
- PSP GU API: https://pspdev.github.io/pspsdk/group__GU.html

No external assets or third-party game code are copied. Source license: MIT.
