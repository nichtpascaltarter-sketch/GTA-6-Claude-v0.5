# State

Read this first. Updated 2026-12-24.

**Milestone:** M0 Control. Everything on this side is being finished; the PC is not connected yet (no branch `evidence`, so no
`0001-check`). `Jobs/0001-check.json` runs as soon as the owner starts the runner.

## Where things stand

- **The owner's first wish** ("make the new game automatically replace the old game when I update the old game"): Neon Tide's side
  is built, reviewed by three fresh agents, fixed and tested in pull request #98 to `main`. Our side is the step `publish`
  and `docs/HANDOVER.md`.
- **PC tools** (`Tools/pc`): the runner and ten steps (check, compile, content, map, play, shots, perf, package, publish, probe).
  All of them pass their tests against a fake engine here; CI runs the same tests in Windows PowerShell 5.1.
- **Unreal project**: project files, settings, input, a walking player and the real sky are written. Unreal has compiled nothing
  of it yet.
- **Maps from data**: `Tools/world` describes the first test map (`Lab`), `Tools/content` builds it inside the editor.
- **Core/**: time with daylight saving, sun, moon and the light of the sky for both cities.

## Being made by agents right now

- `Core/`: car physics; weather and wet streets; data files and frame statistics. The game's test director (it plays the plans in
  `Tests/plans`) waits for the last one.
- A checker that compiles `Source/` here against stand-ins made from Epic's documentation.
- Research on Unreal 5.9, map data and photo references, then its verification; it goes to `docs/research/`.

## Next three steps

1. Merge those pieces, push the test director and `Jobs/0002-first-build.json`.
2. Run the editor scripts here against a stand-in for Unreal's Python module.
3. Choose the two corners of M1 from map data and photos.

## What waits for the owner

See `docs/NEEDS_USER.md`: starting the runner on the PC, merging #98.
