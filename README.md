# The Witness

**Rev 04 · The Lake** brings the fisherman’s son to the foreground. Start on the shore at Capernaum in AD 27, load your family’s boat and follow the consequences of a night on the water through two acts.

[Watch the gameplay](https://alex-blythe.com/games/witness/#rev-04) · [Download for Windows · 3.09 GB](https://sky.alex-blythe.com/games/witness/download/windows?rev=04) · [Release notes](Design/REV-04.md) · [Player guide](LAKE.md) · [Source setup](SETUP.md)

[![View from the market path toward the landing in Capernaum](Captures/Rev04/The-Lake.jpg)](https://alex-blythe.com/games/witness/#rev-04)

## Starting the game

Extract the entire ZIP into a new directory and run **The Witness/Witness.exe**. Choose **Begin** for the Lake story or **Continue** to load its last checkpoint. Select **Rev 03 – Kinneret** to revisit the original three beginnings and their separate saves.

Press **V** to change view, **E** to interact, **J** for the notebook and **M** for the map. During free travel you can ride the donkey near home with **R**. Return to the sleeping mat to skip ahead. Reading the journal pauses the clock.

The Windows package includes the finished cast. The public source leaves out the raw MetaHuman libraries, generated crowd character files and private hosting tools. See [what comes with the source](SETUP.md) before building. The full-resolution [gameplay recording](Captures/Rev04/The-Witness-Lake.mp4) is stored in Git LFS.

## Earlier releases

The sections below describe Kinneret. Previous updates and recordings remain available on the [game page](https://alex-blythe.com/games/witness/#rev-03).

## Rev 03 · At the Water’s Edge

[Watch the three recordings and compare four views](https://alex-blythe.com/games/witness/#rev-03) · [Full notes and measured results](Design/REV-03.md)

Walk from the stalls to the lake. Watch the workers shift their weight before they turn, then follow the twine through the fisherman’s fingers. This revision rebuilds the street surface, eleven house fronts and the planted margins, changes how light moves through the shallows and adds graphics presets.

Press **P** on foot and choose **1** for Balanced, **2** for High or **3** for Ultra. **E** switches Realistic lighting separately. **Backspace** takes you back to the lane.

## Rev 02 · The Road Home

[Watch six Unreal recordings](https://alex-blythe.com/games/witness/#rev-02) · [Read the full revision notes](Design/REV-02.md)

Read the hour from the sun, listen around a corner and find your way home by donkey. The handwritten atlas remembers first encounters. Meals, work, sleep and Temple study shape three traits. Return to the lane for new ground cover, captured gestures, directional shore sound and a choice of lighting.

**J** opens the journal. **T** marks a place to stay. To sleep, walk up to the bed and press **E**. [See the field guide](Design/Hours.md) for the weekly calendar and controls.

## Rev 01 · Life in Capernaum

[Watch both ways the net repair can play out](https://alex-blythe.com/games/witness/#rev-01). At dawn, Hanan and another fisherman discover a tear in the net. Stop to listen, lend a hand or carry on to market. They finish the conversation even if you never press a key.

There are 15 optional encounters across Capernaum, Magdala, Tiberias and Cana. Keep walking and looking around as people talk. Move close and press **Q** to join, then **1** to help or **2** to ask a question. Press **Q** again or walk away to leave before answering. Press **J**, then **6** to see your notes. [Build Rev 01 from source](https://github.com/alexthegreat714/the-witness/blob/f6bd033102620f5466fc6d4a6b206a14f7774941/SETUP.md).

## Market performances

[Browse the ten earlier recordings](https://alex-blythe.com/games/witness/#footage) or [compare the facial animation on a phone](https://alex-blythe.com/games/witness/footage/mouth-and-sunlight-phone.mp4). The December 19 source update adds independent lip movement, softer skin highlights, and new hair and facial animation for villagers.

## Choose your beginning

| Key | Character | Opening |
| --- | --- | --- |
| **1** | Fisherman's son | Carry a lamp down to your family's boat in Capernaum before the storm. |
| **2** | Pharisee's student | Hear two neighbors argue over a cloak in Jerusalem. Decide whom to question. |
| **3** | Roman auxiliary recruit | Sign on in Sebaste and decide how much of your first pay to send home. |

Press **Y** before choosing for gentler scenes. Pick a name and byname. Walk with **WASD**, look with the mouse and press **E** to interact or continue. Choose replies with **1–3**. On a phone, turn the screen sideways and use the [touch controls](Design/SkyPlay.md).

## How you learn

All three begin with zero XP. Press **F** at a work site in Capernaum to take a job. Completing it earns two XP. Mending nets builds **Craft**, weighing goods builds **Trade** and copying records builds **Insight**. Your answers in conversations can also build **Fellowship**, which shortens journeys in Western Galilee. Every four XP in a skill adds a rank, up to rank three. Any character can learn all four skills.

Press **J**, then **5** to see Health, Strength and Intelligence and when each can improve again. Older saves keep their original household and decisions, including the five households that no longer appear on the opening screen. They start tracking XP at zero. To start over, press **J**, then **Shift + R** and confirm.

[Watch the updated residents in Unreal](https://media.githubusercontent.com/media/alexthegreat714/the-witness/main/Captures/The-Witness-Resident-Motion.mp4) · [Download the Windows alpha](https://sky.alex-blythe.com/games/witness/download/windows)

## Inside the alpha

The Unreal Engine 5.9 project opens on foot for the fisherman's son. The student and recruit each make four decisions in the story journal before reaching the same walkable Jordan ford. All three can explore Western Galilee and continue through Pentecost. The later acts use interactive text scenes. The design notes also describe places and missions still in development.

- [The fisherman's son](FISHERMAN.md) follows the first five missions.
- [Western Galilee](WESTERN-GALILEE.md) and [the Jordan](JORDAN.md) cover the playable routes.
- [Story](STORY.md) introduces the three beginnings and the larger campaign.
- [Development notes](BUILD_NOTES.md) cover the environment, character work and earlier prototypes.
- [Sources and credits](REFERENCES.md) list references and third-party materials.

## Run the project locally

Install **Git LFS** before cloning so the maps, characters and recordings download with the code. See [setup](SETUP.md) for the Windows build and optional audio generation.

~~~powershell
git lfs install
git clone https://github.com/alexthegreat714/the-witness.git
cd the-witness
git lfs fsck
~~~

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9. For a quick look without the editor, open [Market-Performances.html](Captures/Market-Performances.html) in the cloned folder to watch the scene and compare five character close-ups.
