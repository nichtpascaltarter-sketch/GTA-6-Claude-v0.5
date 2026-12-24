# Test plans

A plan drives the game on the PC without anybody there. The game reads it with `Core/src/plan.cpp` and carries it out in
`Source/Borderline/Director/`; Core's tests read every file in this folder, so a mistake shows up before it reaches the PC.

    Borderline.exe -BLPlan=<plan.json> -BLOut=<folder>

The folder gets `result.json` (what every step did), the pictures and one table of frame times per recording. The game ends
with 0 all good, 10 a step failed, 11 the map did not start in time, 12 a mistake in the plan. A failed step doesn't stop the
plan.

Lengths are metres on the map (east, north, up), angles degrees, compass angles run clockwise from north. `seconds` is the
time a step lasts, or the longest it may take.

| `do` | what it does | keys |
|---|---|---|
| `ready` | waits until meshes, textures, shaders and map cells are there | `seconds` 1200, `settle` 420 frames without anything missing |
| `sky` | changes the time and the air; what is not given stays | `clock` "2026-10-20 22:30", `clockSpeed` game seconds in a second, `clouds` 0 to 1, `visibility`, `exposure` in steps |
| `place` | puts the player's feet somewhere | `at`, `compass`, `pitch` |
| `shot` | takes a picture; without `at` it is the player's own view | `name`, `at`, `to` or `compass` and `pitch`, `fov` 70 across, `settle` 300, `seconds` 900 |
| `keys` | holds real keys and moves the mouse | `keys` by Unreal's names, `mouse` [right, up] in mouse steps per second, `seconds` |
| `walk` | walks along corners with the same actions as a stick | `path` [[east, north], ...], `pace` stroll, walk or run, `within` 0.6, `seconds` 120 |
| `wait` | lets the game run | `seconds` |
| `expect` | checks a value; the plan fails when it is outside | `gauge`, `least`, `most` |
| `console` | sends console commands | `commands` |
| `repeat` | does its steps several times; pictures get "-2", "-3" | `times`, `steps` |

`walk`, `wait` and `keys` can have `record`: a name under which every frame's times and the video memory are written down.

Gauges: `east`, `north`, `height` (the player's feet), `speed`, `compass`, `pitch` (the player's view), `actors` (things in the
loaded part of the map), `sunElevation`, `groundLux`, `ev100`.
