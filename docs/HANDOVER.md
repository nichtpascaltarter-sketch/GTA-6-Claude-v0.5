# How Borderline replaces the old game

The owner's first wish: "Make the new Game automatically replace the old game when I update the old game."

The old game, Neon Tide, lives on this repository's branch `main` and updates itself on the PC. Since the update of
2026-12-24 it looks for a Borderline build at every start, also in the start that installs an update, and opens
Borderline in its own place. Its side is documented on `main` (README, "Borderline takes over") and tested there by
`tests/updater/handover_test.cpp`. This page is our side.

## The record

`%LOCALAPPDATA%\Borderline\install.json`, written by `Tools/pc/steps/publish.ps1` and by nothing else:

```json
{
  "product": "Borderline",
  "version": "0.1.0",
  "commit": "<40 digits>",
  "published": "2026-12-24T19:00:00Z",
  "replaces": ["NeonTide"],
  "root": "D:\\Borderline\\Builds\\Latest",
  "exe": "Borderline.exe",
  "exe_size": 278528,
  "exe_sha256": "<64 digits>",
  "files": [{ "path": "Borderline\\Binaries\\Win64\\Borderline.exe", "size": 201326592 }]
}
```

- `root` is a full path on a drive of the PC. `exe` and every `path` stay inside it.
- `files` lists every file of the build. Neon Tide checks all sizes and the program's SHA-256 before each start.
- Only `"replaces": ["NeonTide"]` hands over. A build without it can be played from `Builds/Latest`, and Neon Tide
  leaves it alone.
- Neon Tide knows a build by the SHA-256 of this text. `published` makes a commit that is packaged again a new build.

## Rules for the publish step

1. A new build is packaged and started once in a folder of its own. Only one that starts and closes cleanly goes on.
2. If Borderline runs from `Builds/Latest`, the step waits, and gives up for this job after its time limit. It never
   ends the player's game.
3. The record is deleted first. Then the folders change places. The last three builds stay: `Latest` and the two before it.
4. The record is written last, next to its final place, and moved there in one step.
5. `replaces` is set only when the job says `"publish": { "takeover": true }`. The lead does that from the first build that
   has passed the gate (M1), and from then on for every published build.

## What the player sees

- Neon Tide's update arrives as always. The next start opens Borderline, with one message the first time.
- A click on Neon Tide's icon, then a double-click with Shift held down, opens the old game. So does `--neon-tide`. Its
  saves stay where they are.
- A Borderline build that Windows refuses, or that ends with an error in its first minute, is not tried again by itself:
  the old game opens, and the next build is tried. A build that has never closed without an error has ten minutes to show
  one, because Unreal's crash box keeps a crashed game alive until somebody clicks it away. After a later error a message
  says how to open the old game. So a bad build never leaves the owner without a game.

## Keep it working

- `main` must always build `bin\NeonTide.exe` with a `build.bat` in its root folder: installed copies depend on it.
- The packaged `Borderline.exe` in the root folder waits for the real game and returns its exit code. The game must end with
  0 when the player leaves.
- Saves and settings of the player never lie inside a build's folder: a new build takes that folder's place.
