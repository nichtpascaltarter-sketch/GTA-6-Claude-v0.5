# State

Read this first. Updated 2026-12-24.

**Milestone:** M0 Control, not started on the PC: it is not connected yet (no branch `evidence`, so no `0001-check`).

## Where things stand

- **The owner's first wish** ("make the new game automatically replace the old game when I update the old game"): Neon Tide's side
  is built and tested, pull request #98 to `main`. Our side is `docs/HANDOVER.md` and the step `publish`.
- **Core/**: time with daylight saving, sun, moon and the light of the sky for both cities. 12 tests.
- **PC tools** (`Tools/pc/`): the runner, the libraries and the first steps are written; tests follow.
- **Unreal project**: not created yet.
- **Research** on Unreal 5.9, map data and references runs now; the results go to `docs/research/`.

## Next three steps

1. Tests for the PC runner, then the steps map, play, shots, perf, package and publish.
2. The Unreal project with a test director in C++ (simulated input, 4K pictures, frame times).
3. Jobs `0001-check` and `0002-first-build`, ready for the moment the PC is on.

## What waits for the owner

See `docs/NEEDS_USER.md`: starting the runner on the PC, merging #98.
