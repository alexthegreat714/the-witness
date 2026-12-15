# The road to the Jordan

[Story](STORY.md) · [World plan](Design/WORLD.md)

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9 and press Play. Click the viewport to give the game keyboard focus. The previous browser demo is a separate game.

## Choose your beginning

1. The **fisherman's son** starts [Night Catch](FISHERMAN.md) in Capernaum. Carry the lamp down to the boat before the storm arrives.
2. The **Pharisee's student** hears a dispute about a cloak in Jerusalem. Your teacher is listening to the questions you ask.
3. The **Roman auxiliary recruit** signs on in Sebaste. Your mother needs the money and your first winter away is coming.

Press **Y** before choosing for gentler descriptions. Pick a given name and choose whether people know you by your father, town or trade. Existing saves of *The Weight of a Net* still work. In that story, look for your uncle under the olive tree.

| Key | Action |
| --- | --- |
| WASD and mouse | Walk and look around |
| E | Use the marked object, start a conversation or continue after a decision |
| 1–3 | Pick an answer or match a strand |
| Backspace | Step away from a local choice or leave a job |
| J, then 1–4 | Open the journey, reports, faction standing or places page |
| J, then 5 | Check your skills, experience and bonuses |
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

All three begin at zero experience. Completing a paid job earns two XP. Repair a net to gain Craft, weigh goods to gain Trade or copy records to gain Insight. Your responses to other travelers can build Fellowship. Each skill gains a rank every four points, up to rank three. You can develop all four skills in one life.

| Skill | Benefit per rank |
| --- | --- |
| Craft | Save five minutes on net work in Capernaum |
| Trade | Earn one extra copper for weighing goods in the market |
| Insight | Save five minutes at the copyist's table |
| Fellowship | Save five minutes on each western map journey |

When **M** is available, open [Western Galilee](WESTERN-GALILEE.md). Try Magdala's salt market, the scaffold yard in Tiberias or the grape press at Cana. Use **E** at the marker and **1–3** to answer. **Q** recalls a completed encounter. Town work closes at night and on the Sabbath. Roadside encounters remain available.

At the ford you can speak to seven travelers. Face them from a few steps away and press **Q** when their background appears. After witnessing the baptism and making a report, you can stay, return to Capernaum or enter the story journal. In town, each of the four jobs pays once a day. Press **F** at a work site. In the journal, press a number to choose and **E** to read on. All three answers at Pentecost remain open to you.

## What is playable

The lake, west lane, gate and Jordan are physical spaces. The gate skips the journey to the river. The map takes you to Western Galilee, where the roads between the three towns are walkable. The student and recruit each have four interactive scenes before reaching the 3D river. The final twenty scenes use text and decisions. The complete regional map and staging of later acts remain in development. Spoken names use optional synthetic English recordings.

The campaign checkpoints at decisions, job completion and waiting. On return, you start in the appropriate area with your decisions restored. The save does not preserve your exact foot position. Earlier campaigns keep their household and choices, and begin tracking experience at zero. The files are Unreal/Saved/Jordan-v1.txt and its .bak fallback. The original FirstCatch-v1.txt belongs to the older Landing level.

## Rebuild and verify

Follow the [Windows setup guide](SETUP.md) to build the Unreal project. From the repository root, run these checks with the editor closed.

- Run `python Design/check_story.py` to check the story files. After editing the story JSON, run `python Tools/banks_story.py` to regenerate RoadScenes.inl.
- Run `python Tools/test_banks.py --origins` to check the three beginnings and all eight legacy households. Use `python Tools/test_banks.py --experience` for skill progression and saves.
- Once the Unreal editor target is built, run `python Tools/test_jordan_game.py` for the student. Add `--recruit` for the recruit. Each test checks the Skills page, the four opening decisions, checkpoints and a conversation at the ford. Run `python Tools/test_roads_game.py --night --full --voice` for the fisherman's son.
