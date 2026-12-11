# Xbox regression handoff: issue #2

Both reports in [issue #2](https://github.com/GTTeancum/OpenJKDF2ogx/issues/2) are in scope. This is a candidate, not a verified console fix. Use the exact candidate SHA in the draft PR description.

## Build and setup

- Keep the reported release as a comparison: v1.0 is commit `6c05c0c63863ca36a272a9422d8a3a5305c0e48f`. The candidate's source baseline is `5cf556af894fb4f756e6ac30f019228cd8baa8e0` on `master`.
- In a separate checkout at the candidate SHA, use the existing Xbox XDK 5558/VC71 environment from the repository README. Run `build_xbox.bat clean`, then `build_xbox.bat`. Require exit success and a newly generated `build/xbox/release/default.xbe`.
- Use separate test installs/profiles and the same owned game assets and save for before/after. Do not replace the user's active game folder or release artifacts. Use an original Xbox where available. If using xemu, report it as emulator-only; don't label absent hardware/video modes as passed.
- Record console/emulator, video output (480i, 480p, or 720p), dashboard aspect and any display-calibration settings.

## A. BACK / automap freeze

1. Load a normal Jedi Knight single-player level (for example, Nar Shaddaa, mission 1), pick an area where the wall outlines and player marker are easy to see, and press BACK while in gameplay. Try the same route with v1.0 first. Record whether the baseline locks with music still playing.
2. On the candidate, expect the original automap to appear, not just the freeze to disappear. Verify that nearby outlines and player marker draw and update when moving or turning. Toggle BACK off/on at least ten times, then leave the map open while moving and turning for 30 seconds. Check that movement, the pause menu, and HUD stay responsive. The map outlines must not leave trails or a black background. Also smoke-test a Mysteries of the Sith mission if those assets are available.
3. A missing map, stuck frame/input, broken marker, or overlay drawing after BACK is off is a failure. Record any Xbox-only diagnostic lines around the event; don't upload whole logs with private paths.

## B. Crosshair scale and shape

1. In single-player first-person, equip an ordinary blaster, turn the crosshair on, and aim at the same plain wall with no lock-on indicator. Under Setup → Gameplay, test each slider position from minimum to maximum. At a minimum capture the smallest position and 20%, 60%, 100%, and 200%. Use the same samples on v1.0 for comparison.
2. Repeat on 480-line 4:3 and 720p/16:9 if the hardware exposes them. If available, also check 480-line anamorphic 16:9; use its intended display aspect when judging symmetry. At minimum and normal sizes, all four centered arms must remain visible, symmetric, and separate regardless of position. Size must grow monotonically; the normal setting should remain usable. Test that the crosshair toggle still hides it and third-person is unchanged. If a local split-screen session is available, briefly verify each crosshair remains centered in its own viewport.
3. Capture one baseline/candidate comparison with the same mode and settings for each tested mode when practical.

## Report back to this PR

Post one new top-level comment using the format below. Use one verdict per item. If the baseline issue cannot be reproduced, or hardware/mode is unavailable, state that explicitly; don't imply a verified retail fix. Include shortest useful log excerpts or shareable screenshots, and do not merge, publish, or update the original issue.

```
DOT-XBOX-ISSUE-2-RESULT
Candidate SHA: <exact tested SHA>
Hardware / video: <console or xemu version; mode(s); aspect>
A Automap: PASS | FAIL | BLOCKED — <baseline and candidate outcomes>
B Crosshair: PASS | FAIL | BLOCKED — <baseline and candidate outcomes, modes covered>
Evidence: <relevant screenshot or short log excerpt>
```
