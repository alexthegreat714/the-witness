# The Witness · Rev 04 · The Lake

[Watch the recording](https://alex-blythe.com/games/witness/#rev-04) · [Windows download](https://sky.alex-blythe.com/games/witness/download/windows?rev=04) · [Source at rev-04](https://github.com/alexthegreat714/the-witness/tree/rev-04) · [Rev 03](REV-03.md)

The family boat is still on the beach. Hanan wants to leave before dark. Eleazar is counting the nights of fishing it would take to clear the family debt. Somewhere between the fish racks and the water, you have to decide whose advice to follow.

**The Lake is the default campaign in the Windows alpha.** Choose **Begin** for the fisherman’s son. The original three beginnings are still on the title screen under **Rev 03 – Kinneret**. Kinneret and the Lake keep separate saves.

## Watch the new gameplay

[![Looking down the market slope toward the harbor in Capernaum](../Captures/Rev04/The-Lake.jpg)](https://alex-blythe.com/games/witness/#rev-04)

[Full-quality MP4 in Git LFS](../Captures/Rev04/The-Witness-Lake.mp4) · [Web MP4](https://alex-blythe.com/games/witness/footage/rev-04-lake.mp4)

| Time | Scene | What to look for |
| --- | --- | --- |
| 0:00 | Title | Both campaigns share the title screen. The recording begins without an existing save. |
| 0:04 | At the boat | Hanan and Eleazar exchange words while the camera stays behind the player. |
| 0:11 | Loading up | The player moves from the shore to the gear and back to the boat. |
| 0:22 | Capernaum | Follow the slope past the tree toward the market and landing. |
| 0:28 | Notebook | Read the active task, an abbreviated verse and the three traits. |
| 0:30 | Local map | Compare the uncovered ground with the area beyond it. |
| 0:32 | First person | The player looks across the stalls as a rumor passes through the crowd. |
| 0:36 | Riding | The camera pulls farther back for the ride down the slope. |

The 41.83-second edit joins five captures from Unreal Engine 5.9. The image sequence uses a fixed step at 24 fps and a 1600 × 900 viewport. The editor assembled the soundtrack from in-game ambience. The quiet journal section and the cuts between takes are intentional. No real-time frame-rate result is implied.

## The fisherman’s son

**Begin on the shore.** In *A Good Night’s Catch*, Hanan wants the net, the oars and the lamp brought down to his boat. His older son Eleazar is already thinking about the debt. You play the younger son, caught between them. The first job starts on foot before you put out on the lake.

**Choose a campaign.** **Begin** opens the Lake. **Continue** appears once you have a Lake checkpoint. Choose **Rev 03 – Kinneret** for the earlier game, including the Pharisee’s student and Roman auxiliary recruit. Their stories and original voice recordings stay there.

**Keep both saves.** The Lake keeps its own progress. It does not import a Kinneret save. **Begin again** can replace the current Lake checkpoint. Keep your previous installation until you have checked your saves.

## Life around the lake

**Follow the shore.** Capernaum, Bethsaida, Chorazin, Magdala, Tiberias and Hippos each have their own residents and daily routes. The six towns have 558 resident records. Many share a body or outfit, and they appear at different times.

**Find a way to earn.** Look for work with fishing crews, mending nets or moving cargo. There are ten story missions in Act I and fourteen in Act II. Some depend on earlier choices. The current Lake story reaches *The Harvest Is Past*.

**Take the long way.** The campaign also contains 31 side quests and 16 chance encounters. Escort Elisheba in *The Long Way Round*, lend a hand to a stranded cart in *Stuck in the Mud* or hear a dispute over a merchant’s scales in *Short Weight*.

## A week in Capernaum

**Read the daylight.** Look toward the sun during the day or open the notebook with `J`. The biblical hour or night watch appears with a short Scripture reference. Sunrise, shadows and the light over the water change as time passes. The Sabbath comes around each week.

**Remember the way.** Open the map with `M` and press `Z` to switch between the local view and the lake. Unexplored ground stays covered. Follow red for the main story, blue for other work, brown for home, green for food and purple for study. New mission markers depend on what you’ve discovered.

**Rest at home.** The journal and map pause the clock. To sleep, return to the mat at home, press `E` and choose when to wake. There is no time skip in the notebook.

**Build three traits.** Meals, rest, work and study affect Health, Strength and Intelligence. Daily limits keep a single activity from becoming a shortcut. During the day, visit the reading spot. On the Sabbath, listen to the public reading while the market rests.

## Choices that carry forward

*Light story spoilers follow.*

**The convoy.** In *Death and Taxes*, where you go matters. Take the ridge, warn the gate or stay at the harbor. A fourth approach at Yair’s shutter opens through *Between the Lines*. The game remembers which decision you made when the story resumes.

**The ford.** In *Halfway There*, time and the current decide who you can reach. If Avi’s father gets there first, the journal can now distinguish his rescue from yours. Missing both children still lets the story continue.

**A closing window.** Earlier jobs can open different ways into *One Night Only*. Pursue any remaining leads you care about before committing. Several become unavailable after this mission, including jobs tied to the family boat.

## Movement and sound

**Walk away.** You can overhear a conversation, stop to answer or continue walking. Leaving an ordinary exchange ends it without holding the camera on a speaker. A story decision can still require an answer.

**Change your view.** Press `V` to switch between the shoulder camera and first person. The camera moves inward near walls. Hold `Ctrl` or `U` to crouch. During free travel, press `R` by the donkey near home to mount or dismount. Allow space to step down.

**Watch the people.** Principal characters use the existing character rigs, motion clips, paired gaze, blinking and mouth movement timed to the text. The timing of turns varies. Lake dialogue is subtitled. The voice sample library covers Kinneret.

**Listen for the shore.** Water and hull sounds fall away with distance and soften under cover. TreeGen foliage, clustered ground cover, market props, cloud layers and lighter haze change the approach to the landing. Press `7` in the journal to compare lighting settings.

## What we tested

**One path through two acts.** An automated run completed 15 missions across 13 launches. Each new launch loaded the preceding checkpoint. The test checked the family’s outcome, the convoy decision, the informer and earlier journal entries. It placed the player near the next offer, so the entire route was not walked by hand.

**Other outcomes.** Separate checks covered all four convoy outcomes, a failed hiding attempt, rescue credit, Sabbath trading and the communal reading. Another test woke at home, studied, bought a meal and walked away from a conversation. Continue restored all 117 tracked story variables in the checkpoint test.

**Where it still shows.** Crowd models repeat. Clothes can intersect during movement, and the rider still needs work around the hips and saddle. The Lake’s new dialogue still needs voice recordings. The recording uses scripted inputs at 24 frames per second and does not measure performance on your PC.

## Installation and saves

1. Download the current Windows ZIP. Allow about 7 GB of free space to keep the download and extracted copy together.
2. Extract the entire archive to a new directory. Keep the **Engine** and **Witness** folders beside the launcher.
3. Open **The Witness/Witness.exe** on 64-bit Windows with a DirectX 12 graphics card and the Microsoft Visual C++ x64 runtime.
4. Choose **Begin**. After a Lake checkpoint is written, **Continue** takes its place at the top of the menu.

Use WASD to move, Alt to walk slowly, Shift to run, E to interact and the number keys to answer. A and D turn notebook pages. W and S scroll the map. See the [Lake guide](../LAKE.md) for more controls.

The Windows link always serves the current build. The Rev 04 archive is **3,093,647,975 bytes**. Future updates may change the file at the same address. Check the SHA-256 digest against this revision when identifying a downloaded copy.

```
d59b30d1f45d64af74d24dfade21d9899fcb311216093a510c33f7fa108f543e
```

The Lake checkpoint lives in `Saved/SaveGames/witness.json` under the game's user directory. Story checkpoints resume at boundaries. They do not rewind to a particular frame of a conversation. **Begin again** can overwrite your current Lake checkpoint. Keep your earlier copy of the game and saves until you've checked both campaigns.

## Implementation and verification

* **World and story.** [LakeRegion.cpp](../Unreal/Source/WitnessLake/LakeRegion.cpp) handles the player and notebook. [LakeOffers.cpp](../Unreal/Source/WitnessLake/LakeOffers.cpp) checks mission availability. [The Ink sources](../ArtSource/Story/) carry dialogue and story choices. The runtime uses Inkpot.
* **Continuity.** [LakeStory.cpp](../Unreal/Source/WitnessLake/LakeStory.cpp) stores narrative state, visited areas, clues and position. [The campaign test](../Tools/test_lake_chain.py) follows unmodified copies of earlier checkpoints. The tested route reached day 10 with 20 journal entries. Its outcome represents one set of choices.
* **Daily life.** [Townsfolk.cpp](../Unreal/Source/WitnessLake/Townsfolk.cpp) and [TownTalk.cpp](../Unreal/Source/WitnessLake/TownTalk.cpp) handle schedules and encounters. Correcting a conflict between a quest and the communal reading let Yoezer attend services again. The Sabbath check heard him read and spoke with Merab without opening trade.
* **Save isolation.** [The daily life test](../Tools/test_lake_life.py) ran with a disposable stream slot. It checked that a second player’s file and the desktop file remained unchanged. This is a save test, not a network latency measurement.
* **Branch coverage.** The [progression check](../Tools/test_lake_progression.py) explored 1,584 reachable sets of completed quests across six histories. The automated playthrough and individual branch checks cover a subset of the [274 test cases](../Tools/ways/ways.json). Some individual tests set up prerequisite events directly.
* **Archive check.** The final package was extracted, launched from its outer Windows executable and run through the daily-life test. A separate launch loaded Kinneret. The ZIP includes third-party notices in the Licenses directory.

The [source guide](../SETUP.md) explains what a checkout can reproduce. The GitHub snapshot contains gameplay code, scripts, story sources, maps, original assets and the full-quality film. The finished cast is included in the Windows game. Raw MetaHuman character sources, generated character exports, private host utilities, credentials and players' saves are excluded from this repository.

Terrain uses Copernicus GLO-30. Story integration uses Ink and Inkpot. Lettering includes Source Serif 4 and Kalam. See [references](../REFERENCES.md) and the [Lake guide](../LAKE.md) for additional credits.
