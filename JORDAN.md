# The road to the Jordan

[Story](STORY.md) · [World plan](Design/WORLD.md)

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9 and press Play. Click the viewport to give the game keyboard focus. The previous browser demo is a separate game.

## A first morning

Choose **L** for the earlier fisherman's opening shown in this recording. **1** now starts [Night Catch](FISHERMAN.md). Pick a given name and choose whether people know you by your father, town or trade. You can switch to a younger audience presentation with **Y** before choosing an origin. The current version uses gentler writing for selected scenes. Both modes use the same story outcomes and neither depicts graphic executions.

Walk toward the lake. Your uncle is standing at a work table under an olive tree. Follow the marked strand on the rack and bring the fish to Hannah. Before heading home, find the man in blue. His story will sound different by the time you reach the river.

| Key | Action |
| --- | --- |
| WASD and mouse | Walk and look around |
| E | Use the marked object, start a conversation or continue after a decision |
| 1–3 | Pick an answer or match a strand |
| Backspace | Step away from a local choice or leave a job |
| J, then 1–4 | Open the journey, reports, faction standing or places page |
| M, then 1–7 | Travel to a Western Galilee town or roadside stop |
| M, then 8 | Resume the main campaign |
| Q | Revisit a stop or face another young traveler at the Jordan and speak |
| F | Take a paid job at a work site |
| T | Wait for the next watch |
| B, then W / A / D / S | Take the skiff near shore and row, steer or brake |
| V, then B | Change the boat view, then return to shore |
| H | Hide or restore the field display |
| J, then Shift + R | Request a fresh start and confirm before naming a new character |

## What changes

For a detour before you settle the family debt, open [Western Galilee](WESTERN-GALILEE.md) with **M** while on foot. Try Magdala's salt market, the scaffold yard in Tiberias or the grape press at Cana. Use **E** at the marker and **1–3** to answer. **Q** recalls a completed encounter when you return. Each trip on the regional map takes half an hour and each new decision takes fifteen minutes. Town work closes at night and on the Sabbath. Roadside encounters remain available.

The collector wants four coppers. You have one. After the neighbor's warning, you can return to the net rack, row offshore for a catch, or go ahead to the market and copyist. Each job pays once per day. The market and customs desk keep daylight hours. The Sabbath begins at sundown on the sixth day. Net work is still possible then and carries a social cost.

A loaf can help the wounded man. A favor with traders can secure passage without paying the driver. Your choices at the cot and cart determine who gets out. A wanted traveler may lose time and a coin at the gate. Return later and speak to Mother, the clerk or the people at the market. Try the same journey with a different promise and compare the ending.

At the gate, three days pass before you arrive at the ford. You can speak to seven travelers from other backgrounds. Face them from a few steps away and press **Q** when their origin appears. After witnessing the baptism and making a report, you can stay, return to town or enter the story journal. In the journal, press a number to choose and **E** to read on. The final answer at Pentecost carries no reward or penalty.

## What is playable

The lake, west lane, gate and Jordan are physical spaces. The gate skips the journey to the river. The map takes you to Western Galilee, where the roads between the three towns are walkable. The seven other openings each have four interactive scenes before reaching the 3D river. The final twenty scenes use text and decisions. The complete regional map, hours-long prologues, large-scale crowds, combat, voiced dialogue and cinematic miracles remain in development. The character bodies and poses repeat. The spoken names are synthetic English test recordings, with five extra spatial sound sources in the lane and river area.

The campaign checkpoints at decisions, job completion and waiting. On return, you start in the appropriate area with your decisions restored. It does not preserve your exact foot position. The files are Unreal/Saved/Jordan-v1.txt and its .bak fallback. The original FirstCatch-v1.txt belongs to the older Landing level.

## Rebuild and verify

- Edit the JSON in Design. Run `python Tools/banks_story.py` to regenerate RoadScenes.inl. Follow with `python Design/check_story.py` and `python Tools/test_banks.py` to validate data and exercise the portable game rules.
- Close Unreal before running `python Tools/module_link.py` on this desktop. The module uses the project's existing Unreal Build Tool response files.
- The level and imported assets are present. For a fresh import, generate the meshes with Tools/banks_lane.py and Tools/banks_jordan.py, then run `python Tools/run_shore.py banks_install.py`. The importer reuses mesh assets by name. Give replacement meshes a new name. The pre-import backup is Unreal/Saved/Kinneret-before-banks.umap.
- Tools/banks_voice.py uses offline Windows speech for the prototype. Tools/banks_mix.py runs through run_shore.py and imports the lines and spatial ambience. The local language data and existing TreeGen and Galilee assets are required for rebuilding.
- The recording routes use Tools/capture_witness.py with --banks or --pilgrim. They run through the Argus desktop gateway for offscreen rendering. Both use a separate temporary checkpoint file. The first route uses scripted movement input on the actual pawn. The clip is silent and omits the accelerated ending test. Its fixed time step is independent of real-time performance.
- Tools/test_jordan_game.py checks Sychar with Unreal's NullRHI renderer. It exercises the alternate opening, name lookup, optional river conversation and next objective. Tools/banks_verify.py checks the completed fisherman's route and decodes the published walkthrough.
