# Decisions made for the owner

One line each, newest first.

| Date | Decision | Reason |
|---|---|---|
| 2026-12-24 | The PC pushes results as a short chain of commits that starts again every 12 pushes. | Otherwise git sends every picture again each time, or old pictures fill the repository. |
| 2026-12-24 | Results name hardware only as classes ("24 GB or more"), never by name, and paths under the user's profile are masked. | The repository is public. |
| 2026-12-24 | The runner on the PC is started by the owner, once. Neon Tide's updater does not start it. | A game that starts a program that runs whatever is on a branch would surprise anyone. |
| 2026-12-24 | Before M1 has passed its gate, `Core/` only gets what M0 and M1 need: time, sky light, weather and wetness, graphics presets, frame statistics, car parameters. | "Nothing below starts before that" (brief, section 7). |
| 2026-12-24 | Unreal compiles `Core/src` through a small module, `Source/BorderlineCore`. | The same files run in the tests here and in the game. |
| 2026-12-24 | Neon Tide hands over to the first build that passes M1's gate, not to earlier ones. The owner can ask for it earlier. | Before that there are two corners without a game; the old game is better to play. |
| 2026-12-24 | `dev` is a branch with its own root in the old game's repository. | The brief's work branch had to live somewhere, no other repository exists; the two games share no files, and clones stay small. |
