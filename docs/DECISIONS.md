# Decisions made for the owner

One line each, newest first.

| Date | Decision | Reason |
|---|---|---|
| 2026-12-24 | Once Neon Tide hands over, the published build is a Shipping build, and the player's saves and settings lie in `%LOCALAPPDATA%\Borderline`, never in the build's folder. | A new build takes that folder's place. |
| 2026-12-24 | Frame rates are measured in the packaged game when there is one of the same commit, in three rounds after one that does not count; the middle one counts. | The editor program is slower and differs from what the player gets. |
| 2026-12-24 | Pictures reach the cloud as full-size JPEGs of quality 94. The PNGs stay on the PC. | A 4K PNG is 15 to 25 MB, and the evidence holds files up to 20 MB. |
| 2026-12-24 | A step that writes much stops when less than 1 TB would stay free. The owner can set another limit (`least_free_gb` in `.pc/settings.json`). | The brief asks for 1 TB. |
| 2026-12-24 | Test plans (`Tests/plans/*.json`) are text that the game reads: go there, press this, take a picture. | A new test needs no new C++ and no new build. |
| 2026-12-24 | A scene is data made by plain Python (`Tools/world`), and editor Python (`Tools/content`) builds the map from it. | Scenes can be checked and drawn here, without Unreal, and all of `Content/` can be made again. |
| 2026-12-24 | Cars get our own driving model from `Core/` on a Chaos body. | Unreal's Chaos Vehicles plugin is Experimental, and our tests run here in seconds. |
| 2026-12-24 | Substrate is on (Beta in 5.9). Plain materials keep to the old inputs, which work without it too. | The brief asks for it; the old inputs are the fallback. |
| 2026-12-24 | The plugins Unreal MCP, AllToolsets and Fab are off in the game's project. Work with them happens in a project of its own. | They are Experimental and have broken builds and packages. |
| 2026-12-24 | The camera's exposure never opens further than EV100 4 by itself. | Otherwise night looks like day. |
| 2026-12-24 | The PC pushes results as a short chain of commits that starts again every 12 pushes. | Otherwise git sends every picture again each time, or old pictures fill the repository. |
| 2026-12-24 | Results name hardware only as classes ("24 GB or more"), never by name, and paths under the user's profile are masked. | The repository is public. |
| 2026-12-24 | The runner on the PC is started by the owner, once. Neon Tide's updater does not start it. | A game that starts a program that runs whatever is on a branch would surprise anyone. |
| 2026-12-24 | Before M1 has passed its gate, `Core/` only gets what M0 and M1 need: time, sky light, weather and wetness, graphics presets, frame statistics, car parameters. | "Nothing below starts before that" (brief, section 7). |
| 2026-12-24 | Unreal compiles `Core/src` inside the game's module: one file with one `#include` for each, in `Source/Borderline/Rules`. | The same files run in the tests here and in the game, and one module is less to load. |
| 2026-12-24 | Neon Tide hands over to the first build that passes M1's gate, not to earlier ones. The owner can ask for it earlier. | Before that there are two corners without a game; the old game is better to play. |
| 2026-12-24 | `dev` is a branch with its own root in the old game's repository. | The brief's work branch had to live somewhere, no other repository exists; the two games share no files, and clones stay small. |
