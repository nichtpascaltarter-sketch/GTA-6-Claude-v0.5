# What only the owner can do

Newest needs on top of each group. Everything else goes on without these.

## Blocks the work on the PC

1. **Start the job runner on the PC.** Nothing can be compiled, played or photographed before that. In PowerShell (use another
   drive if there is no `D:`; the path must have no blanks and about 1 TB free):
   ```
   git clone --branch dev https://github.com/nichtpascaltarter-sketch/GTA-6-Claude-v0.5.git D:\Borderline
   D:\Borderline\start_pc.cmd
   ```
   Leave the window open. The first start asks once for the GitHub sign-in, because the results are pushed to the branch
   `evidence`. Good to know: this window runs whatever is on the branch `dev`, so only you and your Claude sessions should be able
   to push there.
2. **Unreal Engine 5.9 with its C++ parts and a compiler.** The first job checks both and says what is missing. Unreal needs
   "Engine Source" or at least the core components in the Epic Games Launcher; the compiler is MSVC v14.50 (or v14.44) with
   Windows SDK 10.0.26100 from the Visual Studio Installer.
3. **City Sample's folder.** The brief says it comes in the chat; it has not come yet. Tell it there, or write it on the PC into
   `D:\Borderline\.pc\settings.json`:
   ```json
   { "city_sample": "D:\\Folder\\CitySample" }
   ```
   The same file takes `"least_free_gb": 500` when the drive has less than the 1 TB free that the steps ask for.

## For the change from Neon Tide to Borderline

4. **Merge pull request #98** into `main` and let Neon Tide update itself once. From then on it opens Borderline as soon as a
   finished build is on the PC. "Finished" means: the first build that has passed the gate of M1. If you want to start with an
   earlier, unfinished build, say so.

## For M1, once the first build runs

5. **MetaHuman**, once: in the Epic Games Launcher add "MetaHuman Creator Core Data" to Unreal 5.9 (about 40 GB). Then open
   any MetaHuman character in the editor, click the button that makes its rig, sign in and accept the terms. After that,
   scripts can make Michael and Marie without anybody at the PC.
6. **Fab**, once: open Fab in the editor or the launcher, sign in and accept the licence with the first free download.
   Without it, surfaces and trees come from Poly Haven and ambientCG, which need no account.
7. **May Claude use Epic content that is marked "NoAI"?** Some free Epic packs carry that mark on Fab: the Game
   Animation Sample, the MetaHuman Crowd Sample and the separate pack City Sample Buildings (the City Sample project itself
   does not). It forbids training AI on them; whether an AI may build a game with them is for you to decide. Until you say
   yes, they are left out.
8. **Only if long pictures fail** with "GPU timeout": Windows ends a graphics program that needs more than 2 seconds for one
   piece of work. The first path-traced 8K photos may need that limit raised in the registry (as administrator). The
   report will say so if it happens.

## Parts of the setup that are missing

9. **The folder `.claude/`** with the hooks (`run-on.sh`) and **the hourly task** that the brief describes are not in this
   repository. Without them no new session starts by itself when one ends. Either add them, or say that Claude should make them.
10. **This repository is public**, so everything on `dev` and `evidence` can be read by anyone. Making it private would stop Neon
   Tide's updates, which read `main` without a sign-in.
