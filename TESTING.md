# Testing and release status

## Executed on host (Linux, ordinary C compiler)

`sh tests/run.sh` compiled the portable core with C99, `-Wall -Wextra -Werror`, and ran these regression tests:

| Test | Result |
|---|---|
| Neon Awakening physics solver | Pass, 945 simulation ticks |
| Circuit Breaker physics solver | Pass, 1016 simulation ticks |
| Hyperdrive physics solver | Pass, 1140 simulation ticks |
| Empty custom level completion | Pass |
| Jump, spike and block collision, jump-pad bounce | Pass |
| Deterministic checkpoint replay | Pass |
| Level file round-trip and invalid spawn rejection | Pass |
| Corrupt primary level recovery from backup | Pass |
| Progress/settings round-trip and missing file handling | Pass |

The solver branches over legal grounded jump decisions and merges equivalent vertical states. These results establish a valid route through each built-in level under the portable physics implementation; they do not prove every player can complete it or that hardware timing matches the simulation.

## Not executed

- Native PSP cross-compilation and EBOOT packaging (no PSPDEV compiler / Docker available in authoring environment; network access to GitHub unavailable).
- Emulator boot, graphics, audio, input, editor UI and suspend tests (PPSSPP unavailable).
- Real PSP 3006 testing (physical device unavailable), frame pacing, memory use, audio latency and XMB boot compatibility.
- GitHub Actions workflow execution; workflow supplied, not run.

## Hardware acceptance checklist

1. Run CI; confirm the PBP structure check passes. Install the entire resulting artifact, not just the executable.
2. In PPSSPP, confirm XMB title icon, main menu, all buttons, all three levels and editor flow; inspect logs for errors.
3. On the PSP, launch from Memory Stick under 6.61 PROmod. Verify boot, clean HOME exit, and repeated relaunches. No firmware modifications.
4. Enable debug overlay. Record FPS and frame time in each level and in a densely filled custom editor page. Target ~60 FPS / ~16.7 ms per frame over five minutes, not merely a peak FPS value.
5. Check rhythm alignment on the first beat and near the end of each level; repeat after pause and checkpoint restart. Tune sync offset if necessary. Verify volume 0 and 100.
6. Test repeated deaths, checkpoint creation/removal, automatic checkpoint recovery, victory, pause, restart, and editor playtest return. Verify practice does not overwrite normal progress.
7. Place each brush, erase, change tracks and length, save, exit and reload. Test maximum level length, rapid buttons, missing music, corrupted saves, and a nearly full Memory Stick using backed-up data.
8. Suspend during gameplay, resume, and test the pause recovery and audio. Repeat with headphones. Note that device-specific audio recovery has not been measured.

Known limitations: one saved custom slot, looping music rather than full-length songs, simplified collision hitboxes, no online services, no arbitrary soundtrack import, and no certified hardware performance yet.
