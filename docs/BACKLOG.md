# Backlog

In order. Each item has the check that ends it. Fewer than ten left: review the whole game and add twenty.

## M0 Control

1. **PC runner**: fetches `dev`, runs each job once with time limits, pushes masked results. *Check: `Tools/pc/tests` green on
   Windows PowerShell 5.1 in CI, with a fake engine.*
2. **Steps**: check, compile, content, map, play, shots, perf, package, publish. *Check: each one runs against the fake engine in CI,
   passes on success and fails on each kind of failure.*
3. **Unreal project**: targets, modules, config, C++ with the test director. *Check: `compile` comes back green from the PC.*
4. **0001-check** on the PC. *Check: `evidence/0001-check/result.json` says ok.*
5. **0002-first-build**: compile, content, map, play, shots, perf, package. *Check: every step came back with its proof.*

## M1 Two perfect corners

6. **Choose the two corners** from map data and photos: about 60 x 60 m each. *Check: a page per corner with its real measures,
   light, materials and at least five photo links.*
7. **Map data** for both corners, cleaned: roadbeds, kerbs, sidewalks, footprints, heights, terrain, trees, street furniture.
   *Check: overlay with the real map, measures within 20 cm; terms and credits in `docs/ASSETS.csv`.*
8. **Scene files** and their builder in the editor. *Check: the scene opens on the PC with every object where the map says.*
9. **Sky and weather**: sun, moon, sky, clouds, fog, rain, wet surfaces in physical units. *Check: a white card in the noon sun
   measures 100,000 lux within 10 %.*
10. **Streets** as real geometry: asphalt, patches, cracks, kerbs, drains, covers, markings, puddles. *Check: close-up at 50 cm.*
11. **Façades** of the New York corner. *Check: eye-level and close-up pictures next to photos.*
12. **Façades** of the Ocean Drive block. *Check: the same.*
13. **Michael and Marie** as MetaHumans, three faces each. *Check: face close-ups, walk without sliding feet.*
14. **One drivable car** per corner. *Check: drives, brakes and slides as its data says; interior, glass, lights.*
15. **Sound** of both corners. *Check: every surface and the rain have their own.*
16. **Gate for the New York corner.**
17. **Gate for the Ocean Drive block.**

## Later

The systems of M2 start when both corners have passed.
