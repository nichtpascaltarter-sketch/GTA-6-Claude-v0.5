# Borderline

An original open-world crime game for Windows PC, set in New York and Miami, with two playable leads: Michael and Marie.
Built with Unreal Engine 5.9. The full brief is in [CLAUDE.md](CLAUDE.md), the state of the work in
[docs/STATE.md](docs/STATE.md).

This branch, `dev`, has its own history and its own files. The branch `main` of this repository holds the older game Neon Tide,
which opens Borderline in its place as soon as a build is ready ([docs/HANDOVER.md](docs/HANDOVER.md)).

## Start the PC

The game is built and played on the owner's PC. This runs once; it asks for the GitHub sign-in the first time:

```
git clone --branch dev https://github.com/nichtpascaltarter-sketch/GTA-6-Claude-v0.5.git D:\Borderline
D:\Borderline\start_pc.cmd
```

The window that opens fetches this branch every minute, runs the jobs in `Jobs/` and pushes the results to the branch
`evidence`. While it is open the PC does not go to sleep. Closing it stops everything.

## What is where

| Folder | What |
|---|---|
| `Core/` | the rules of the game in plain C++, tested without Unreal: `Core/run_tests.sh` |
| `Source/`, `Config/`, `Borderline.uproject` | the Unreal project |
| `Data/` | cleaned map data and scenes as text |
| `Tools/pc/` | the job runner and its steps, for the PC |
| `Tools/ue/` | scripts that build `Content/` inside the editor |
| `Tools/models/` | scripts that make models in Blender |
| `Jobs/` | jobs for the PC |
| `docs/` | state, backlog, decisions, reports, what needs the owner |

`Content/`, builds, models and textures are made on the PC and never committed.
