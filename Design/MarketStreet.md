# The market lane in Capernaum

This pass covers the street between the shore, the customs booth and Hanan’s house. The five principal market roles are Miriam, the widow, the salter, the centurion’s cook and the clerk. The rest of Galilee keeps its existing actors.

## In the playable build

* Market traders and selected street residents use captured turns, weight shifts, conversational gestures and handwork. The source and credits for the 14 clips are in [StreetClips.md](../ArtSource/RigLab/Movement/StreetClips.md).
* StreetMatcher scores current pose, joint velocities and two future trajectory samples using UE Pose Search feature comparison. The game owns locomotion, contacts and playback on its segmented bodies. There is no authored Pose Search database or Motion Matching animation blueprint in this build.
* The reach solver uses Control Rig two-bone IK. StreetCloth pins a small Chaos particle panel at the belt and drives the tunic hem. The rest of the garment still uses mesh deformation.
* Ground contact and worn surfaces use baked stall positions and existing scanned texture sources. Four separate planted areas replace the orange flower patches. The new ground cover is local to this lane.
* The five market faces in the player remain the existing rigs until new head and garment fits pass in moving gameplay.

## Reproduce the checks

Run from the game directory. These local checks use isolated gameplay sessions.

```text
python -B Tools/test_street_mocap.py
python -B Tools/test_street_finishes.py --installed
python -B Tools/test_street_game.py
python -B Tools/test_street_game.py --join
python -B Tools/test_street_game.py --ask --check-head-fallback
python -B Tools/test_street_delivery.py
python -B Tools/test_market_metahumans.py
python -B Tools/test_market_assembly.py
python -B Tools/run_shore.py market_metahumans.py --grooms
python -B Tools/run_shore.py market_assembly.py --all
```

The fallback test expects no assembled classes. Once all five Blueprints are present, switch to `--head-preview`. This checks for actual eye and jaw movement on each hidden head before showing it. Check face alignment, veils, hair shadows and eye direction in the same shot from both sides. Keep the five blueprints out of the shipping cast until there is also a runtime curve driver and its packaged test.

## Character pipeline

The project’s editable sources are in `/Game/Developers/Witness/MarketCast`. The generator retains one asset per role and recipe. `market_assembly.py --stage --all` through run_shore.py creates independent working copies. Without a write switch the script only checks the selected assets.

Only the explicit `--epic` switch uses MetaHuman Creator’s online rig and texture services. With no role selection the first request is for Miriam. `--all` includes the other four in sequence. Each successful stage saves before proceeding. An unsuccessful stage stops the batch. `--build` assembles the optimized high-quality character from staged data and leaves unrelated Blueprints untouched. Use the desktop GPU gateway for assembly and rendering.

`market_studio.py` is a local head study in an unsaved editor world. It uses Creator preview data. A portrait does not prove the online service supplied the final rig, or that the gameplay actor can use it. The market reel uses consecutive fixed-step Unreal shots with production dialogue and spatial ambience synchronized to the game cues after capture.
