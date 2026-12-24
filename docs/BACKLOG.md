# Backlog

In order. Each item has the check that ends it. Fewer than ten left: review the whole game and add twenty.

## M0 Control

1. **Pieces from the agents** into `dev`: data files and frame statistics, weather, car physics, the checker for `Source/`.
   *Check: `Core/run_tests.sh` green with both compilers, no findings left from the reviewers.*
2. **Test director** in C++ (plans, simulated input, 4K pictures, frame times). *Check: compiles in the checker; plans pass
   their own tests.*
3. **Editor scripts** run here against a stand-in for Unreal's Python module. *Check: the map `Lab` is built without an error, and
   a wrong name is found.*
4. **0001-check** on the PC. *Check: `evidence/0001-check/result.json` says ok.*
5. **0002-first-build**: compile, probe, content, map, play, shots, perf, package. *Check: every step came back with its proof.*

## M1 Two perfect corners

6. **Confirm the two corners**: Water and Dover Street, and the 1400 block of Ocean Drive (`docs/research`), about 60 x 60 m each. *Check: a page per corner with its real measures,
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

- **Saves and settings** in `%LOCALAPPDATA%\Borderline`, in every configuration. *Check: they survive a new published build.*
