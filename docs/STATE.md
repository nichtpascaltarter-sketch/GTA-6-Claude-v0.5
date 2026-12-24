# State

Read this first. Updated 2026-12-24.

**Paused by the owner on 2026-12-24. Go on only when they say so (then delete `WAIT.txt`).** No agent
runs. Everything that was made is on this branch.

**Milestone:** M0 Control. The PC is not connected yet (no branch `evidence`, so no `0001-check`). `Jobs/0001-check.json` and
`Jobs/0002-first-build.json` run as soon as the owner starts the runner.

## Where things stand

- **The owner's first wish** ("make the new game automatically replace the old game when I update the old game"): Neon Tide's side
  is built, reviewed, fixed and tested in pull request #98 to `main`, which the owner merges. Our side is the step `publish`
  and `docs/HANDOVER.md`.
- **PC tools** (`Tools/pc`): the runner and ten steps. A first build goes the whole way against a fake engine (`test_11`).
- **Core/**: time, sky light, weather and wet streets, data files, frame statistics, test plans. 59 tests pass with GCC and Clang.
  Weather, data files and frame statistics have not been reviewed by a second agent.
- **Unreal project**: settings, input, a walking player, the real sky and the test director (`Source/Borderline/Director`) are written.
  Unreal has compiled nothing of it yet.
- **Maps from data**: `Tools/world` describes the test map `Lab`, `Tools/content` builds it inside the editor. Not run in Unreal yet.
- **M1 corners**: New York: Water and Dover Street (40.708710, -74.000917). Miami: the 1400 block of Ocean Drive. Cleaned data in
  `Data/corners/`, measures in `docs/research/nyc-data.md` and `miami-data.md`, the scripts that fetched it in `Tools/mapdata/`.

## Unfinished pieces

- `Core/unfinished/`: car physics without tests; nothing compiles it. Move it to `Core/` once it has tests.
- `Tools/dev/`: `unreal_check.py` compiles `Source/` against stand-ins made from Epic's documentation; it was still being built.
  `page.py` and `ue.py` read Epic's documentation.

## Next three steps

1. Read what the PC sent, if the runner was started, and make `compile` green.
2. Finish the checker for `Source/` and the car physics; have the weather, data and statistics code reviewed.
3. A stand-in for Unreal's Python module, so that `Tools/content` runs here before it reaches the PC.

## What waits for the owner

See `docs/NEEDS_USER.md`: starting the runner on the PC, merging #98.
