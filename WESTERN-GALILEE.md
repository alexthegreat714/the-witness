# Western Galilee

[Browse the recorded route](Captures/Western-Galilee.html) · [Play the 88-second Unreal capture](Captures/20261213-195628/Western-Galilee.mp4)

![The approach to the salting vats in Magdala](Captures/20261213-195628/view0088.png)

## A day on the road

Use **J**, then **4** for the [field atlas](Design/Hours.md#field-atlas). Press **M** outside the journal and **R** to see the roads when travel is available. Unvisited destinations keep their numbers until you learn their names. You can walk the roads to discover them too.

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9, press Play and give the game window keyboard focus. In [Night Catch](FISHERMAN.md), travel opens after the fifth mission. The student and recruit can open the map during their journal scenes. Press **M**, then **1** to visit Magdala. Look for the cloth above Miriam's stall. She has a weight in her hand and a line of customers waiting. If you want to see how cargo changes hands on the lake, finish Dan's order before you leave the port.

| Map key | Place | What to look for |
| --- | --- | --- |
| 1 | Magdala | The blue awning, Ezra's leaking jar and the potter's cart near the shore |
| 2 | Tiberias | A scaffold with one too many carriers, the clerk's account and a courier with a plain basket |
| 3 | Cana | A winepress, six jars in a wedding courtyard and a grower in the vineyard |
| 4 | Coast road | A stranded cart between the two ports |
| 5 | Cana spring | The line of travelers waiting for water |
| 6 | Ridge road | Two men doing one paid job on the climb above Tiberias |
| 7 | Orchard road | A pilgrim from Sychar looking for a seat in the shade |
| 8 | Campaign | Return to your current main story checkpoint |

**Walk the circuit** along the shore from Magdala to the cart and on to Tiberias. Take the inland road past the ridge shelter, follow the bend through the orchards into Cana, and go downhill past the spring to return to Magdala. This covers the four main roads, about 770 meters on a compressed map. Walk with **WASD** and turn with the mouse. **M** shows your position and progress. Press **M** again to put away the map. You can use any of the first seven numbers to travel directly from the map. Each trip costs half an hour on the game clock.

**Talk and work.** Approach the person at the gold marker and press **E**. Answer with **1–3**, then **E** to return to the street. **Backspace** steps away before you decide. Each decision takes 15 game minutes. The towns keep market hours and observe the Sabbath. **T** guides you to local [lodging](Design/Hours.md#a-place-to-sleep). The four road encounters stay available. Press **Q** near someone you've helped to recall your answer. Each stop pays out once per playthrough.

**Follow the cargo.** Dan's seal can earn you another copper at the scaffold or the press. Splitting the load leaves a trace at the spring. Your choices carry back to the main game through your purse, bread, honor and faction relationships. Visit Cana before giving your account at the Jordan and the household is still preparing for the feast. Visit the court for the first time after giving that account and the servants have a different story. Returning to the same speaker lets you recall the version you witnessed.

## Build notes

The three towns and four rural stops share a continuous surface in the saved Kinneret map. Travel between this district and the earlier campaign areas uses the map. The scale and town plans serve gameplay and are fictionalized. The new conversations are written scenes. The 31 residents reuse existing character models with changes in posture and facing. Ten location sounds reuse the existing sound library. The towns and fields use 700 TreeGen plant placements. The lake uses the same wave material and clock as the original harbor. The playable skiff remains at Capernaum.

- The current playable assets are in `Unreal/Content/FirstCatch/West`. The landscape, town meshes and TreeGen placements come from `Tools/roads_land.py`, `roads_magdala.py`, `roads_tiberias.py` and `roads_cana.py`. `roads_install.py` imports the four manifests into Kinneret. No regeneration is required for play.
- Decisions, landmarks, input and the map are in `Unreal/Source/Witness/West*.inl`. Checkpoints include regional decisions, the last stop and the version of the wedding you saw. Saves from the preceding Jordan build can still load with the new district unexplored.
- From the project directory, `python Tools/test_banks.py` checks the portable campaign and regional logic. `python Tools/test_roads_game.py` uses the Unreal movement and input handlers to visit all 13 speakers and return to the campaign. `python Tools/test_roads_game.py --walk` traverses the four roads on foot and checks the arrival order. These tests use an isolated preview save.
- [Main campaign guide](JORDAN.md) · [World design](Design/WORLD.md) · [Project guide](README.md)

The preview uses the in-game pawn, HUD and numbered responses. It covers one selection per conversation at accelerated reading speed. Audio is disabled during recording and every third simulation frame is sampled. See `Tools/roads_route.py` for the route. To check the later Cana scene and the return to the chronicle, use `python Tools/test_roads_game.py --feast`. Run `python Tools/roads_review.py --verify-assets` to verify the imported meshes and material paths.
