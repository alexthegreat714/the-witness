# The road to the Jordan

[Watch the walk](Captures/20261213-185610/The-Jordan.mp4) · [View the ending from the test run](Captures/20261213-185610/view0683.png) · [Story](STORY.md) · [World plan](Design/WORLD.md)

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9 and press Play. Click the viewport to give the game keyboard focus. The previous browser demo is a separate game.

## Choose your beginning

1. The **fisherman's son** starts [Night Catch](FISHERMAN.md) in Capernaum. Carry the lamp down to the boat before the storm arrives.
2. The **Pharisee's student** hears a dispute about a cloak in Jerusalem. Your teacher is listening to the questions you ask.
3. The **Roman auxiliary recruit** signs on in Sebaste. Your mother needs the money and your first winter away is coming.

Press **Y** before choosing for gentler descriptions. Pick a given name and choose whether people know you by your father, town or trade. The older recording follows *The Weight of a Net*, which remains playable from existing saves. In that story, look for your uncle under the olive tree.

| Key | Action |
| --- | --- |
| WASD and mouse | Walk and look around |
| E | Use the marked object, start a conversation or continue after a decision |
| 1–3 | Pick an answer or match a strand |
| Backspace | Step away from a local choice or leave a job |
| J, then 1–4 | Open the journey, reports, faction standing or places page |
| J, then 5 | Check Health, Strength, Intelligence and the next chance to improve each |
| G | Eat at your table or a stall, or use spare bread on the road |
| N, then E at the destination | Take a basket from a stall and deliver it |
| M, then 9, then E | Confirm a journey to the Temple court when travel opens |
| M, then 1–7 | Travel to a Western Galilee town or roadside stop |
| M, then 8 | Resume the main campaign |
| Q | Revisit a stop or face another young traveler at the Jordan and speak |
| F | Take a paid job at a work site |
| T | Find a bed or enter at the door. Face the bed, press E, choose a time and confirm with E. Backspace cancels. |
| J, then 4 or M | Read the [field atlas](Design/Hours.md#field-atlas) without advancing time |
| Arrow keys, F, V, E on the map | Change region or selection, filter, zoom, track a marked site |
| B, then W / A / D / S | Take the skiff near shore and row, steer or brake |
| V, then B | Change the boat view, then return to shore |
| H | Hide or restore the field display |
| J, then Shift + R | Request a fresh start and confirm before naming a new character |

## What changes

Every origin can develop all three [traits](Design/Hours.md#body-and-mind). Eating restores available Health and Strength. A good meal before hard work or six hours of sleep helps build your health. With more strength you can hold a wounded traveler longer between stops and recover faster while hauling nets. If heavy work is out of reach, eat for free at your lodging.

Finish cases at the [Temple court](Design/Hours.md#the-temple-court) to build Intelligence. At level two you can check the ledger twice as quickly and earn another copper for packing fish or delivering a basket. The game remembers your earlier practice and the people you helped across saves.

When **M** is available, open [Western Galilee](WESTERN-GALILEE.md). Try Magdala's salt market, the scaffold yard in Tiberias or the grape press at Cana. Use **E** at the marker and **1–3** to answer. **Q** recalls a completed encounter. Town work closes at night and on the Sabbath. Roadside encounters remain available.

At the ford you can speak to seven travelers. Face them from a few steps away and press **Q** when their background appears. After witnessing the baptism and making a report, you can stay, return to Capernaum or enter the story journal. In town, each of the four jobs pays once a day. Press **F** at a work site. In the journal, press a number to choose and **E** to read on. The final answer at Pentecost carries no reward or penalty.

## What is playable

The lake, west lane, gate and Jordan are physical spaces. The gate skips the journey to the river. The map takes you to Western Galilee, where the roads between the three towns are walkable. The student and recruit each have four interactive scenes before reaching the 3D river. The final twenty scenes use text and decisions. The complete regional map and staging of later acts remain in development. Spoken names use optional synthetic English recordings.

The campaign checkpoints at decisions, job completion and waiting. On return, you start in the appropriate area with your decisions restored. Earlier campaigns keep their household and choices, and begin tracking experience at zero. The files are Unreal/Saved/Jordan-v1.txt and its .bak fallback. The original FirstCatch-v1.txt belongs to the older Landing level.

## Rebuild and verify

- Edit the JSON in Design. Run `python Tools/banks_story.py` to regenerate RoadScenes.inl. Follow with `python Design/check_story.py` and `python Tools/test_banks.py` to validate data and exercise the portable game rules.
- Close Unreal before running `python Tools/module_link.py` on this desktop. The module uses the project's existing Unreal Build Tool response files.
- The level and imported assets are present. For a fresh import, generate the meshes with Tools/banks_lane.py and Tools/banks_jordan.py, then run `python Tools/run_shore.py banks_install.py`. The importer reuses mesh assets by name. Give replacement meshes a new name. The pre-import backup is Unreal/Saved/Kinneret-before-banks.umap.
- Tools/banks_voice.py uses offline Windows speech for the prototype. Tools/banks_mix.py runs through run_shore.py and imports the lines and spatial ambience. The local language data and existing TreeGen and Galilee assets are required for rebuilding.
- The recording routes use Tools/capture_witness.py with --banks or --pilgrim. They run through the Argus desktop gateway for offscreen rendering. Both use a separate temporary checkpoint file. The first route uses scripted movement input on the actual pawn. The clip is silent and omits the accelerated ending test. Its fixed time step is independent of real-time performance.
- Run `python Tools/test_banks.py --origins` for the three new-game options, skill access and all eight saved household IDs. With the Unreal editor target built, run `python Tools/test_jordan_game.py` for the student and add `--recruit` for the recruit. Each test plays all four opening choices, checks experience and checkpoints, talks to a traveler at the ford and advances the next objective. Run `python Tools/test_roads_game.py --night --full --voice` for the fisherman's son.
