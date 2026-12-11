# Issue #2: Xbox retest

Test both issue items against the exact candidate SHA in the draft PR description. The previous revision passed the xemu automap check but did not fix crosshair centering or 720p arm symmetry. Do not reuse previous candidate results for this revision.

## Preflight and build

- Use a clean, separate candidate worktree. Keep the working checkout, installed game, and saves intact.
- XDK 5558 / VC71 is required. Check that both generated `src/globals.c` and `src/globals.h` are present before building. They are ignored by Git and not made by the Xbox batch file. If missing, copy the matching pair from the known working Xbox checkout into the candidate worktree only; do not commit them. If there is no matching pair, mark all six test cells BLOCKED.
- Run `build_xbox.bat clean`, then `build_xbox.bat`. Verify a fresh `build/xbox/release/default.xbe` and record its SHA-256. Use a separate installation with your owned game data. The reported baseline is v1.0 (`6c05c0c63863ca36a272a9422d8a3a5305c0e48f`).
- Label the actual platform (retail Xbox or xemu and version), output mode and aspect, and safe-zone settings. Verify the actual output rather than inferring it from a dashboard option. A result in one mode does not substitute for another.

## Required matrix: run both checks in every row

| Actual output | A: BACK opens and closes a live automap | B: crosshair geometry and slider |
| --- | --- | --- |
| 480i 4:3 | Test on this build | Test on this build |
| 480p 4:3 | Test on this build | Test on this build |
| 720p 16:9 | Test on this build | Test on this build |

If a mode is unavailable, mark both of its cells BLOCKED. Mark an individual cell BLOCKED if you could not complete its check. Never report an overall pass unless all six cells pass. Supplemental 480-line anamorphic, split-screen, or Mysteries of the Sith checks are useful but do not replace the matrix.

**A. Automap.** Load the same Nar Shaddaa save in each mode. Toggle BACK ten times, then move and turn for 30 seconds with the map open. The map must show live outlines and player marker over the moving world, not freeze or paint a black rectangle. Verify the map disappears after BACK and START still pauses. Record the baseline freeze where you already observed it, but do not invent baseline results in other modes.

**B. Crosshair.** In first person with a blaster, aim at a plain surface with no lock-on marker, at the same position with no firing. Exercise all 11 slider steps. At 0%, 20%, and 100% in every mode, save native, unscaled screenshots and measure all four arms and their midpoint against the active viewport. Expect four separated arms, equal opposite lengths, no right/down offset (at most a half-pixel center tie), and visibly distinct 0% and 20% sizes. The 4:3 and native 720p rows should also have equal horizontal and vertical arm lengths. Verify off hides the reticle again. Do not fail the intentionally unchanged growing center gap on its own.

## Report on this PR

Make one new top-level comment, not an edit of an earlier result. Report PASS, FAIL, or BLOCKED **per cell**, include exact SHAs and short non-sensitive evidence. No merge, release, source push, or updates to the original issue.

```
DOT-XBOX-ISSUE-2-RETEST
Candidate SHA: <exact commit tested>
XBE SHA-256: <fresh binary, or BLOCKED>
Platform / calibration: <Xbox or xemu version, aspect, safe-zone>
480i 4:3 — A Automap: <verdict + evidence>; B Crosshair: <verdict + arm lengths and center>
480p 4:3 — A Automap: <verdict + evidence>; B Crosshair: <verdict + arm lengths and center>
720p 16:9 — A Automap: <verdict + evidence>; B Crosshair: <verdict + arm lengths and center>
Evidence: <native screenshots or first actionable build failure>
```
